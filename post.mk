$(BIN)/develop: src/develop.cpp src/core.hpp src/negative.hpp src/develop.inl src/print.inl | $(BIN)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

FF_INC?=-Iworkshop/codecs/usr/include/x86_64-linux-gnu
FF_LIBS?=-l:libavcodec.so.61 -l:libavutil.so.59 -l:libavformat.so.61
$(BIN)/press: src/press.cpp src/core.hpp src/negative.hpp src/develop.inl src/print.inl | $(BIN)
	$(CXX) $(CPPFLAGS) $(FF_INC) $(CXXFLAGS) $< -o $@ $(FF_LIBS)
