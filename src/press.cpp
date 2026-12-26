// One in-process pass for the presentation and the text-free camera monitor.
// Decode the RGB negative once. Do all work on the same display-order frame.
#include "core.hpp"
#include "negative.hpp"
#include <omp.h>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/opt.h>
}
struct Camera { float exposure=1; };
struct FilmLook { float glow=1,grain=1,flare=1,sat=1; };
#include "develop.inl"
#include "print.inl"
namespace press {
constexpr int W=1920,H=804,FPS=24,N=W*H;
constexpr AVRational rate{FPS,1},timebase{1,FPS};
void require(bool condition,string message){if(!condition)throw runtime_error(message);}
int success(int result,string info){
    if(result<0){
        char error[AV_ERROR_MAX_STRING_SIZE];
        av_strerror(result,error,sizeof error);
        throw runtime_error(info+" ("+string(error)+")");
    }
    return result;
}
struct Timer {
    double cpu=0;
    clock_t tick;
    Timer& start(){tick=clock();return *this;}
    void stop(){cpu+=double(clock()-tick)/CLOCKS_PER_SEC;}
};
struct Decoder {
    AVFormatContext *input=nullptr;
    AVCodecContext *reader=nullptr;
    AVPacket *packet=nullptr;
    AVFrame *neg=nullptr;
    int stream=-1;
    void open(const string &path){
        success(avformat_open_input(&input,path.c_str(),nullptr,nullptr),"Open "+path);
        success(avformat_find_stream_info(input,nullptr),"Find image plane");
        stream=success(av_find_best_stream(input,AVMEDIA_TYPE_VIDEO,-1,-1,nullptr,0),"Select negative");
        auto spec=input->streams[stream]->codecpar;
        auto codec=avcodec_find_decoder(spec->codec_id);
        require(codec,"Decoder missing");
        reader=avcodec_alloc_context3(codec);
        success(avcodec_parameters_to_context(reader,spec),"Load decoder parameters");
        reader->thread_count=1;
        success(avcodec_open2(reader,codec,nullptr),"Initialize decoder");
        require(reader->width==W&&reader->height==H,"Unexpected negative size");
        packet=av_packet_alloc();
        neg=av_frame_alloc();
    }
    void close(){
        av_frame_free(&neg);
        av_packet_free(&packet);
        avcodec_free_context(&reader);
        avformat_close_input(&input);
    }
    template<class Sink> int process(Sink put,int limit){
        int count=0;
        bool done=false;
        do {
            int r=av_read_frame(input,packet);
            if(r==AVERROR_EOF)done=true;
            else{
                success(r,"Short negative");
                if(packet->stream_index!=stream){av_packet_unref(packet);continue;}
            }
            success(avcodec_send_packet(reader,done?nullptr:packet),"Decode source");
            av_packet_unref(packet);
            while(true){
                int state=avcodec_receive_frame(reader,neg);
                if(state==AVERROR(EAGAIN)||state==AVERROR_EOF)break;
                success(state,"Read decoded image");
                require(neg->format==AV_PIX_FMT_GBRP10LE&&neg->color_range==AVCOL_RANGE_JPEG&&
                        neg->colorspace==AVCOL_SPC_RGB,"Only camera log RGB accepted");
                if(neg->pts!=AV_NOPTS_VALUE)
                    require(av_rescale_q(neg->pts,input->streams[stream]->time_base,timebase)==count,
                            "Dropped or repeated negative frame");
                put(*neg,count++);
                av_frame_unref(neg);
                if(limit&&count==limit)return count;
            }
        }while(!done);
        return count;
    }
};
struct Encoder {
    AVFormatContext *out=nullptr;
    AVCodecContext *writer=nullptr;
    AVPacket *packet=nullptr;
    AVStream *track=nullptr;
    AVFrame *yuv=nullptr;
    int written=0;
    bool active=false;
    void open(string path,float crf,string preset,int threads){
        success(avformat_alloc_output_context2(&out,nullptr,"mp4",path.c_str()),"Create "+path);
        auto codec=avcodec_find_encoder_by_name("libx264");
        require(codec,"libx264 unavailable");
        writer=avcodec_alloc_context3(codec);
        track=avformat_new_stream(out,nullptr);
        writer->width=W;writer->height=H;
        writer->time_base=timebase;writer->framerate=rate;
        writer->pix_fmt=AV_PIX_FMT_YUV420P;writer->thread_count=threads;
        writer->sample_aspect_ratio={1,1};
        writer->color_range=AVCOL_RANGE_MPEG;
        writer->color_primaries=AVCOL_PRI_BT709;
        writer->color_trc=AVCOL_TRC_BT709;
        writer->colorspace=AVCOL_SPC_BT709;
        writer->chroma_sample_location=AVCHROMA_LOC_CENTER;
        writer->gop_size=48;
        writer->max_b_frames=3;
        writer->flags|=AV_CODEC_FLAG_GLOBAL_HEADER;
        auto option=[this](string k,string v){success(av_opt_set(writer->priv_data,k.c_str(),v.c_str(),0),"Set "+k);};
        option("preset",preset);
        option("crf",to_string(crf));
        option("tune","film");
        option("x264-params","aq-mode=3:aq-strength=0.84:deblock=-1,-1:chromaloc=1:open-gop=0:scenecut=32:rc-lookahead=16");
        success(avcodec_open2(writer,codec,nullptr),"Open encoder");
        track->time_base=timebase;
        track->avg_frame_rate=rate;
        success(avcodec_parameters_from_context(track->codecpar,writer),"Track parameters");
        success(avio_open(&out->pb,path.c_str(),AVIO_FLAG_WRITE),"Write "+path);
        success(avformat_write_header(out,nullptr),"Start track");
        packet=av_packet_alloc(); yuv=av_frame_alloc();
        yuv->width=W;yuv->height=H;yuv->format=writer->pix_fmt;yuv->sample_aspect_ratio={1,1};
        yuv->color_range=writer->color_range;yuv->colorspace=writer->colorspace;
        yuv->color_primaries=writer->color_primaries;yuv->color_trc=writer->color_trc;
        yuv->chroma_location=writer->chroma_sample_location;
        success(av_frame_get_buffer(yuv,32),"Output buffer");
        active=true;
    }
    void push(AVFrame* next){
        success(avcodec_send_frame(writer,next),"Encode");
        while(true){
            int e=avcodec_receive_packet(writer,packet);
            if(e==AVERROR(EAGAIN)||e==AVERROR_EOF)return;
            success(e,"Complete encode");
            packet->stream_index=track->index;
            packet->duration=1;
            av_packet_rescale_ts(packet,timebase,track->time_base);
            success(av_interleaved_write_frame(out,packet),"Mux encoded frame");
            written++;
            av_packet_unref(packet);
        }
    }
    void close(int count){
        if(!active)return;
        push(nullptr);
        require(written==count,"Encoder frame count");
        success(av_write_trailer(out),"Seal print");
        av_frame_free(&yuv);
        avcodec_free_context(&writer);
        av_packet_free(&packet);
        success(avio_closep(&out->pb),"Close print");
        avformat_free_context(out);
    }
    // Rec.709 limited-range matrix at full precision followed by a centred
    // 2x2 chroma aperture. Dither is fixed in the gate, decorrelated in x,y.
    // Keep black and reference white exactly on their legal code values.
    static inline float threshold(int x,int y){
        const unsigned h=h32(uint(x)+uint(y)*0x6e624eb7u);
        return .5f+.68f*(float(h>>9)/8388608.f-.5f);
    }
    template<class T>void convert(int id,const T *image){
        yuv->pts=id;
        success(av_frame_make_writable(yuv),"Allocate delivery planes");
        constexpr float scale=1.f/65535.f;
        #pragma omp parallel for
        for(int j=0;j<H;j+=2){
            uint8_t* y0=yuv->data[0]+j*yuv->linesize[0];
            uint8_t* y1=y0+yuv->linesize[0];
            uint8_t* cb=yuv->data[1]+(j/2)*yuv->linesize[1];
            uint8_t* cr=yuv->data[2]+(j/2)*yuv->linesize[2];
            for(int i=0;i<W;i+=2){
                float bd=0,rd=0;
                auto pixel=[&](const T* c,int x,int y)->uint8_t{
                    float r=float(c[0])*scale,g=float(c[1])*scale,b=float(c[2])*scale;
                    float l=.2126f*r+.7152f*g+.0722f*b;
                    bd+=b-l;rd+=r-l;
                    return uint8_t((16+219*l)+threshold(x,y));
                };
                const T *p=image+3*(j*W+i);
                y0[i]=pixel(p,i,j);
                y0[i+1]=pixel(p+3,i+1,j);
                y1[i]=pixel(p+3*W,i,j+1);
                y1[i+1]=pixel(p+3*(W+1),i+1,j+1);
                cb[i/2]=uint8_t((128+bd*(28.f/(1.f-.0722f)))+threshold(i,j+H));
                cr[i/2]=uint8_t((128+rd*(28.f/(1.f-.2126f)))+threshold(i+1,j+H));
            }
        }
    }
};
struct Readback {
    ofstream f;
    vector<uint8_t> last;
    string proof;
    void write(int frame,AVFrame& yuv,int first){
        if(!f.is_open())return;
        long long sum=0,sum2=0,white=0,black=0,delta=0;
        if(last.empty())last.resize(N);
        for(int j=0;j<H;j++){
            uint8_t* row=&yuv.data[0][j*yuv.linesize[0]];
            uint8_t* prev=last.data()+j*W;
            for(int i=0;i<W;i++){
                int v=row[i]-16;
                sum+=v;sum2+=v*v;white+=v>=218;black+=v<=1;
                delta+=std::abs(row[i]-prev[i]);prev[i]=row[i];
            }
        }
        double mean=sum/double(N),var=sum2/double(N)-mean*mean;
        f<<frame<<','<<mean<<','<<sqrt(std::max(0.,var))<<','<<double(white)/N<<','<<double(black)/N<<','
         <<(frame==first?-1:delta/double(N))<<'\n';
    }
    void still(const vector<uint16_t>& src,int frame){
        if(proof.empty())return;
        constexpr int side=4;
        ofstream p(proof+"-"+pad(frame,4)+".ppm",ios::binary);
        p<<"P6\n"<<W/side<<" "<<H/side<<"\n255\n";
        vector<uint8_t> pix(W*H*3/(side*side));
        for(int y=0;y<H;y+=side)for(int x=0;x<W;x+=side)for(int k=0;k<3;k++){
            int total=0;
            for(int j=0;j<side;j++)for(int i=0;i<side;i++)total+=src[((y+j)*W+x+i)*3+k];
            pix[((y/side)*(W/side)+x/side)*3+k]=uint8_t((total+2056)/4112);
        }
        p.write((const char*)pix.data(),pix.size());
        require(bool(p),"Write process proof");
    }
};


struct Gate {
    string path,neutral,print,titles,metrics,preset="veryfast",proof;
    int threads=1,shot=0,first=0,expect=0,limit=0;
    float ev=0,crf=14.35f,neutralCRF=15.5f;
    bool quiet=true;
    Gate(int argc,char **argv){
        for(int i=1;i<argc;i++){
            string k=argv[i];auto val=[&](){
                if(++i>=argc)throw runtime_error("No value for "+k);
                return string(argv[i]);
            };
            if(k=="--negative")path=val();
            else if(k=="--print")print=val();
            else if(k=="--neutral")neutral=val();
            else if(k=="--titles")titles=val();
            else if(k=="--proof")proof=val();
            else if(k=="--csv")metrics=val();
            else if(k=="--preset")preset=val();
            else if(k=="--crf")crf=stof(val());
            else if(k=="--monitor-crf")neutralCRF=stof(val());
            else if(k=="--ev")ev=stof(val());
            else if(k=="--threads")threads=stoi(val());
            else if(k=="--first")first=stoi(val());
            else if(k=="--shot")shot=stoi(val());
            else if(k=="--expect")expect=stoi(val());
            else if(k=="--limit")limit=stoi(val());
            else if(k=="--verbose")quiet=false;
            else throw runtime_error(k);
        }
        require(shot>=1&&shot<=51&&first>=0&&expect>0&&first+expect<=9216&&
                threads>=1&&!path.empty()&&(!neutral.empty()||!print.empty())&&
                path!=print&&path!=neutral&&neutral!=print,"Invalid section");
    }
    void run(){
        if(quiet)av_log_set_level(AV_LOG_ERROR);
        omp_set_num_threads(threads);
        clock_t t0=clock();
        Decoder camera;Encoder m,p;
        camera.open(path);
        Timer dev,encode;
        Readback check;
        if(!metrics.empty()){
            check.f.open(metrics);
            require(bool(check.f),"Image readback CSV");
            check.f<<"frame,mean,sd,white,black,delta\n";
        }
        check.proof=proof;
        if(!neutral.empty())m.open(neutral,neutralCRF,preset,threads);
        if(!print.empty())p.open(print,crf,preset,threads);
        printlab::Finishing film(W,H,shot);
        printlab::Titles words;
        if(!titles.empty())words.open(titles);
        Image scene(W,H);
        vector<uint16_t> dst(3*N);
        float lin[1024];uint16_t table[1024];
        for(int k=0;k<1024;k++){
            lin[k]=negative::decode(k)*exp2f(ev);
            table[k]=uint16_t(monitor(negative::decode(k))*65535.f+.5f);
        }
        auto frame=[&](const AVFrame &raw,int i){
            dev.start();
            int id=first+i;
            #pragma omp parallel for
            for(int y=0;y<H;y++){
                auto plane=[&](int c){return reinterpret_cast<const uint16_t*>(raw.data[c]+y*raw.linesize[c]);};
                auto R=plane(2),G=plane(0),B=plane(1);
                for(int x=0,k=y*W;x<W;x++,k++){
                    if(m.active){
                        dst[3*k]=table[R[x]];
                        dst[3*k+1]=table[G[x]];
                        dst[3*k+2]=table[B[x]];
                    }
                    if(p.active)scene.p[k]=V(lin[R[x]],lin[G[x]],lin[B[x]]);
                }
            }
            if(m.active){
                m.convert(i,dst.data());
                dev.stop();encode.start();m.push(m.yuv);encode.stop();dev.start();
            }
            if(p.active){
                film.scatter(scene);
                uint seed=h32(id+57413u);
                #pragma omp parallel for
                for(int y=0;y<H;y++)for(int x=0,k=y*W;x<W;x++,k++){
                    V c=film.develop(scene,k,x,y,seed);
                    dst[3*k]=uint16_t(c.r*65535.f+.5f);
                    dst[3*k+1]=uint16_t(c.g*65535.f+.5f);
                    dst[3*k+2]=uint16_t(c.b*65535.f+.5f);
                }
                words.apply(dst.data(),id);
                p.convert(i,dst.data());
            }
            check.write(id,*(p.active?p.yuv:m.yuv),first);
            if(i==0||i==expect-1||id%36==18)check.still(dst,id);
            dev.stop();
            encode.start();
            if(p.active)p.push(p.yuv);
            encode.stop();
            if(i%12==11)cerr<<"Frame "<<id<<"   CPU "<<(clock()-t0)/double(CLOCKS_PER_SEC)<<" s"<<endl;
        };
        int n=camera.process(frame,limit);
        camera.close();
        require(n==expect,"Negative length mismatch");
        encode.start();m.close(n);p.close(n);encode.stop();
        double elapsed=(clock()-t0)/double(CLOCKS_PER_SEC);
        cerr<<"Exposures "<<n<<" CPU s/frame "<<elapsed/n
            <<" develop "<<dev.cpu/n<<" encode "<<encode.cpu/n
            <<" input "<<(elapsed-dev.cpu-encode.cpu)/n<<endl;
    }
};
}
int main(int argc,char**argv)try{
    press::Gate g(argc,argv);g.run();return 0;
}catch(std::exception& e){cerr<<"press: "<<e.what()<<endl;return 1;}
