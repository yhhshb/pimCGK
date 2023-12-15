#!/bin/sh

debian_realpath() {
    f=$@;
    if [ -d "$f" ]; then
        base="";
        dir="$f";
    else
        base="/$(basename "$f")";
        dir=$(dirname "$f");
    fi
    dir=$(cd "$dir" && /bin/pwd);
    echo "$dir$base";
}

THIS_PATH=$0
THIS_FULL_PATH=$(dirname $(debian_realpath "$0"))
PIMCGK_DIR=$(dirname "$THIS_FULL_PATH")
BUILD_DIR=$PIMCGK_DIR/build
RESULTS_DIR=$PIMCGK_DIR/results
RESULTS=$RESULTS_DIR/results.csv
PIMBENCHMARK=$BUILD_DIR/"pimCGK benchmark"
DPUSUBROUTINE=$BUILD_DIR/"dpuSubroutine"

NSEQ=2556
NTHREADS=64
NDPUS=2556

mkdir -p $RESULTS_DIR

if [ ! -f $RESULTS ]
then
    echo "n,sequence length,bucket size,embedding trials,threads,dpus,mutation probability,indel fraction,extension probability,seed,cgk cpu time,cgk dpu time" > $RESULTS
fi

for D in 1 10 100 1000 10000 ; do
    for B in 2 100 1000 10000 100000; do
        $PIMBENCHMARK -x $DPUSUBROUTINE -n $NSEQ -b $B -d $D -t $NTHREADS -u $NDPUS -m 0.1 -f 0.5 -e 0.1 -c >> $RESULTS
    done
    $PIMBENCHMARK -x $DPUSUBROUTINE -n $NSEQ -d $D -t $NTHREADS -u $NDPUS -m 0.1 -f 0.5 -e 0.1 -c >> $RESULTS
done


