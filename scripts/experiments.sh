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
PIM_RESULTS=$RESULTS_DIR/pim_results.csv
ED_RESULTS=$RESULTS_DIR/ed_results.csv
PIMBENCHMARK=$BUILD_DIR/"pimCGK benchmark"
DPUSUBROUTINE=$BUILD_DIR/"dpuSubroutine"

NSEQ=2556
NTHREADS=64
NDPUS=2556

mkdir -p $RESULTS_DIR

if [ ! -f $PIM_RESULTS ]
then
    echo "n,sequence length,bucket size,embedding trials,threads,dpus,mutation probability,indel fraction,extension probability,seed,check,cgk cpu time,cgk dpu time" > $PIM_RESULTS
fi

MUTATION_PROBABILITY=0.1
INDEL_FRACTION=0 # 0 otherwise there might be buffer MRAM overflows due to indels
EXTENSION_PROBABILITY=0 # 0 same reason as above

for D in 1 10 100 ; do
    for B in 2 100 1000 10000 100000 ; do
        $PIMBENCHMARK -x $DPUSUBROUTINE -n $NSEQ -b $B -d $D -t $NTHREADS -u $NDPUS -m $MUTATION_PROBABILITY -f $INDEL_FRACTION -e $EXTENSION_PROBABILITY -c >> $PIM_RESULTS
    done
    $PIMBENCHMARK -x $DPUSUBROUTINE -n $NSEQ -d $D -t $NTHREADS -u $NDPUS -m $MUTATION_PROBABILITY -f $INDEL_FRACTION -e $EXTENSION_PROBABILITY -c >> $PIM_RESULTS
done

