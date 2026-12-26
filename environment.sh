# Source from the project root after activating the Python environment.
mkdir -p workshop/cache
export PYTHONPATH="$PWD/src${PYTHONPATH:+:$PYTHONPATH}"
if [ -d "$PWD/workshop/python-deps" ]; then
    export PYTHONPATH="$PWD/workshop/python-deps:$PYTHONPATH"
fi
export XDG_CACHE_HOME="$PWD/workshop/cache"
export OMP_NUM_THREADS=1
export OPENBLAS_NUM_THREADS=1
export TMPDIR="$PWD/workshop"
