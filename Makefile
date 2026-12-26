CPPFLAGS:=-Iworkshop/tools/usr/include
CXXFLAGS:=-std=c++20 -march=native -O3 -ffast-math -fopenmp -fno-math-errno -fno-trapping-math -fmax-errors=4 -Wno-volatile
LDLIBS:=-l:libembree4.so.4
BIN:=workshop/bin
.PHONY: all prep plates
all: $(BIN)/tare
prep:
	mkdir -p $(BIN) workshop/drafts workshop/meshes workshop/tests
	bash src/bootstrap.sh
$(BIN)/model: src/model.cpp src/noise.hpp src/core.hpp src/build.hpp src/fleet.hpp src/skin.hpp src/gannet.inl
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@
workshop/meshes/complete: $(BIN)/model
	mkdir -p workshop/meshes
	$(BIN)/model
	touch $@
$(BIN)/plans: src/plans.cpp src/trace.hpp src/normals.hpp src/core.hpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@ $(LDLIBS)
plates: $(BIN)/plans workshop/meshes/complete
	mkdir -p workshop/drafts design/plans
	$(BIN)/plans 2400
	for f in workshop/drafts/*.ppm; do convert "$$f" "design/plans/$$(basename $$f .ppm).png"; done
$(BIN)/tare: src/movie.cpp src/negative.hpp src/sortie.hpp src/core.hpp src/trace.hpp src/normals.hpp src/noise.hpp src/fracture.hpp $(wildcard src/*.inl)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@ $(LDLIBS)

