// Reproduce the old mismatch with two explicit rounding choices. Keep
// contraction off except for the fmaf call under test.
#include <math.h>
#include <stdio.h>

int main(void){
    const int lengths[]={8400,2840,934,535,1990};
    puts("length_m,seam,knot,old_change_mm");
    for(int i=0;i<5;i++){
        const int length=lengths[i];
        double worst=-1;
        int seam=0,knot=0;
        for(int j=1;j<=4;j++){
            float seed=313*j+length;
            // Any fitted point projects to at most sqrt(.5) in u.
            for(int n=-15;n<=15;n++){
                float k=n*.048f;
                float p=11.46f*k;
                volatile float rounded=.15f*seed;
                float u=p+rounded;
                float v=fmaf(.15f,seed,p);
                double delta=fabs(sinf(u)-sinf(v))*.007*length*1000.;
                if(delta>worst){worst=delta;seam=j;knot=n;}
            }
        }
        printf("%d,%d,%d,%.4f\n",length,seam,knot,worst);
    }
    return 0;
}
