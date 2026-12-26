CPPFLAGS:=-Iworkshop/tools/usr/include
CXXFLAGS:=-std=c++20 -march=native -O3 -ffast-math -fopenmp -fno-math-errno -fno-trapping-math -fmax-errors=4 -Wno-volatile
LDLIBS:=-l:libembree4.so.4
BIN:=workshop/bin
MAPS:=workshop/maps
PYTHON?=python3
SKY_INPUTS:=research/data/starmap.exr research/data/height.tif research/plates/albedo.jpg
HULL_MAPS:=$(addprefix $(MAPS)/,marks.b plating0.f plating1.f plating2.f plating3.f plating4.f plating5.f plating6.f)
.PHONY: all prep plates ready restore render-assets procedural studies

# The default target never downloads data. A checkout with restored inputs
# can prepare everything locally, including the full-resolution sky maps.
all: procedural
ifeq ($(words $(wildcard $(SKY_INPUTS))),3)
all: $(MAPS)/sky.f $(MAPS)/moon.f
else
	@echo "No local sky sources. Run make ready to fetch the four research inputs and bake the missing maps."
endif

$(BIN) $(MAPS) workshop/drafts workshop/meshes workshop/tests:
	mkdir -p $@

prep: | $(BIN) $(MAPS) workshop/drafts workshop/meshes workshop/tests
	bash src/bootstrap.sh

restore:
	$(PYTHON) -B src/restore.py --render

# Read the makefile again after restoring files. This also works with -j.
ready: prep restore
	$(MAKE) render-assets

render-assets: procedural $(MAPS)/sky.f $(MAPS)/moon.f
procedural: $(BIN)/tare workshop/meshes/complete $(MAPS)/giant.f $(HULL_MAPS)

$(BIN)/model $(BIN)/tare $(BIN)/plans $(BIN)/clouds: | $(BIN)
$(BIN)/model: src/model.cpp src/noise.hpp src/lattice.hpp src/core.hpp src/build.hpp src/fleet.hpp src/skin.hpp src/gannet.inl src/bay.inl src/deck.inl src/director.inl src/gallery.inl src/custody.inl src/escort.inl src/traction.inl
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@
workshop/meshes/complete: $(BIN)/model
	mkdir -p workshop/meshes
	$(BIN)/model
	touch $@

# Optional tier 1 Compact refit. Read an existing TARE_MESH_DIR and stage a
# separate cache so the original geometry and qualification stay reproducible.
WHEEL_DIR ?= workshop/wheels/meshes
.PHONY: wheels wheels-check
$(BIN)/wheels: src/wheels.cpp src/core.hpp src/build.hpp src/gallery.inl src/trace.hpp src/edge-optics.hpp src/clast.hpp src/fracture.hpp src/noise.hpp src/lattice.hpp | $(BIN)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@
wheels: $(BIN)/wheels
	$(PYTHON) -B design/review/flight/wheels.py --build $< --output "$(WHEEL_DIR)"
wheels-check:
	$(PYTHON) -B design/review/flight/wheels.py --check --output "$(WHEEL_DIR)"

$(BIN)/plans: src/plans.cpp src/trace.hpp src/edge-optics.hpp src/clast.hpp src/normals.hpp src/core.hpp src/noise.hpp src/lattice.hpp src/fracture.hpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@ $(LDLIBS)
plates: $(BIN)/plans workshop/meshes/complete
	mkdir -p workshop/drafts design/plans
	$(BIN)/plans 2400
	for f in workshop/drafts/*.ppm; do convert "$$f" "design/plans/$$(basename $$f .ppm).png"; done
$(BIN)/tare: src/movie.cpp src/negative.hpp src/sortie.hpp src/core.hpp src/trace.hpp src/edge-optics.hpp src/clast.hpp src/normals.hpp src/noise.hpp src/lattice.hpp src/fracture.hpp src/rupture.hpp $(wildcard src/*.inl)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@ $(LDLIBS)

$(BIN)/clouds: src/clouds.cpp src/noise.hpp src/lattice.hpp src/core.hpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@

$(MAPS)/giant.f: $(BIN)/clouds | $(MAPS)
	$(BIN)/clouds
	test "$$(wc -c < $@)" -eq 402653184

# Grouped targets regenerate the whole set if even one member is absent.
$(HULL_MAPS) &: src/plates.py | $(MAPS)
	$(PYTHON) -B src/plates.py details

$(MAPS)/sky.f $(MAPS)/moon.f &: src/plates.py $(wildcard $(SKY_INPUTS)) | $(MAPS)
	$(PYTHON) -B src/restore.py --check starmap.exr height.tif albedo.jpg
	$(PYTHON) -B src/plates.py atlas

studies: render-assets
	$(BIN)/tare --w 480 --quality 1 --cpu 2 --spp 1 --neutral --shot 1 --to 51 --dir workshop/studies


include post.mk
