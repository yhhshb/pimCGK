import os
import sys
import gzip
import random
from xmlrpc.client import Boolean

enc_nuc_table = [
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 5, 4, 4,
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 0, 4, 1,  4, 4, 4, 2,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  3, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 0, 4, 1,  4, 4, 4, 2,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  3, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4
]

"""
enc_nuc_table_extended deals with letters different from 
{A, C, G, T, N} by simply replacing them with one non-ambigous DNA
U -> T
R -> G | Y -> C | K -> G | M -> A | S -> C |W -> A
B -> A | D -> C | H -> G | V -> T
Note that B, D, H and V are mapped to the letters they
do not represent for sure. This breaks the definition
but it is only to have a deterministic choice for the
replacement. DO NOT USE THIS TABLE other than set comparisons.
"""
enc_nuc_table_extended = [
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 5, 4, 4, #5 is the gap character '-' -> it should be filtered out
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 0, 0, 1,  1, 4, 4, 2,  2, 4, 4, 2,  4, 0, 4, 4, 
    4, 4, 3, 2,  3, 3, 3, 0,  4, 2, 4, 4,  4, 4, 4, 4, 
    4, 0, 0, 1,  1, 4, 4, 2,  2, 4, 4, 2,  4, 0, 4, 4, 
    4, 4, 3, 2,  3, 3, 3, 4,  4, 2, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4, 
    4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4
]

dec_nuc_table = ['A', 'C', 'G', 'T', 'N']

base_for = "ACGT"
base_rev = "TGCA"
comp_tab = str.maketrans(base_for, base_rev)

def is_gzipped(fastx_path: str) -> bool:
    gzipped = True
    with gzip.open(fastx_path, 'r') as fh:
        try:
            fh.read(1)
        except OSError:
            gzipped = False
    return gzipped

def read(fp): # this is a generator function
    last = None # this is a buffer keeping the last unprocessed line
    while True: # mimic closure; is it a bad idea?
        if not last: # the first record or a record following a fastq
            for l in fp: # search for the start of the next record
                if l[0] in '>@': # fasta/q header line
                    last = l.rstrip() # save this line #FIXED removed l[:-1] because last char was ignored
                    break
        if not last: break
        name, seqs, last = last[1:].partition(" ")[0], [], None
        for l in fp: # read the sequence
            if l[0] in '@+>':
                last = l.rstrip()#FIXED removed l[:-1] because last char was ignored
                break
            seqs.append(l.rstrip())#FIXED removed l[:-1] because last char was ignored
        if not last or last[0] != '+': # this is a fasta record
            yield name, ''.join(seqs), None # yield a fasta record
            if not last: break
        else: # this is a fastq record
            seq, leng, seqs = ''.join(seqs), 0, []
            for l in fp: # read the quality
                seqs.append(l.rstrip())#FIXED removed l[:-1] because last char was ignored
                leng += len(l) - 1
                if leng >= len(seq): # have read enough quality
                    last = None
                    yield name, seq, ''.join(seqs) # yield a fastq record
                    break
            if last: # reach EOF before reading enough quality
                yield name, seq, None # yield a fasta record instead
                break

def fasta_write(fp, name: str, seq: str, last: bool = True):
    if last: fp.write(">{}\n{}".format(name, seq))
    else: fp.write(">{}\n{}\n".format(name, seq))

def fastq_write(fp, name:str, seq: str, qual: str, last: bool):
    if last: fp.write(">{}\n{}\n+{}".format(name, seq, qual))
    else: fp.write(">{}\n{}\n+{}\n".format(name, seq, qual))

def length(fp) -> int:
    """Return sum of contig lengths"""
    total_length = 0
    for _, seq, _ in read(fp):
        total_length += len(seq)
    return total_length

def alphabet_ok(seq: str, letters: set) -> bool:
    for letter in seq:
        if letter not in letters: return False
    return True

def random_ok(prob: float) -> bool:
    return random.uniform(0, 1) < prob

def __count_main(args):
    count = 0
    with open(args.i, "r") as ifh:
        for _, _, _ in read(ifh):
            count += 1
    print(count)

def __split_main(args):
    if (args.i): ifh = open(args.i, "r")
    else: ifh = sys.stdin
    for name, seq, _ in read(ifh):
        name = name + ".fasta"
        output_file = os.path.join(args.o, name)
        with open(output_file, "w") as ofh:
            fasta_write(ofh, name, seq, True)
    ifh.close()

def __filter_main(args):
    if (args.i): ifh = open(args.i, "r")
    else: ifh = sys.stdin
    if (args.alphabet):
        alphabet = set()
        if args.nocase: args.alphabet = args.alphabet.upper() + args.alphabet.lower()
        for letter in args.alphabet:
            alphabet.add(letter)
    names = None
    if (args.names):
        names = set()
        with open(args.names, "r") as nh:
            for name in nh:
                names.add(name.strip())
    if (args.o): ofh = open(args.o, "w")
    else: ofh = sys.stdout
    counter = 0
    for name, seq, _ in read(ifh):
        ok = True
        if (args.alphabet): ok = ok and alphabet_ok(seq, alphabet)
        if (args.randomize): ok = ok and random_ok(args.randomize)
        if (names):
            if name not in names: ok = False 
        # other filters
        if (ok): 
            fasta_write(ofh, name, seq, False)
            counter += 1
        if (counter == args.count): break
    ofh.close()
    ifh.close()

def __names_main(args):
    if (args.i): ifh = open(args.i, "r")
    else: ifh = sys.stdin
    for name, _, _ in read(ifh):
        print(name)
    ifh.close()

def __merge_main(args):
    with open(args.output, "w") as ofh:
        for f in args.input:
            with open(f, "r") as ifh:
                for name, seq, qual in read(ifh):
                    fastq_write(ofh, name, seq, qual, False)

if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("__default")
    subparsers = parser.add_subparsers(dest="command")

    parser_count = subparsers.add_parser("count", help="Count fastx records")
    parser_count.add_argument("-i", help="input multi-fastx file [stdin]", type=str, required=False)

    parser_split = subparsers.add_parser("split", help="Split multi-fastx into multiple fasta files")
    parser_split.add_argument("-i", help="input multi-fastx file [stdin]", type=str, required=False)
    parser_split.add_argument("-o", help="output folder", type=str, required=True)

    parser_filter = subparsers.add_parser("filter", help="filter records based on multiple criteria")
    parser_filter.add_argument("-i", help="input multi-fastx fastx file [stdin]", type=str, required=False)
    parser_filter.add_argument("-o", help="output filtered file [stdout]", type=str, required=False)
    parser_filter.add_argument("-a", "--alphabet", help="remove all sequences with letters not in alphabet [ACGT]", type=str, default="ACGT")
    parser_filter.add_argument("-c", "--count", help="stop when <c> sequences have passed", type=int, required=False)
    parser_filter.add_argument("-r", "--randomize", help="select sequences by probability [1]", type=float, required=False)
    parser_filter.add_argument("-n", "--names", help="txt file containing names of sequences to be kept", type=str, required=False)
    parser_filter.add_argument("--nocase", help="ignore case when parameter are group of letters", action="store_true")

    parser_names = subparsers.add_parser("names", help="print record headers")
    parser_names.add_argument("-i", help="input multi-fastx fastx file [stdin]", type=str, required=False)

    parser_merge = subparsers.add_parser("merge", help="merge multiple files")
    parser_merge.add_argument("-i", "--input", help="Input filenames", type=str, nargs="+", required=True)
    parser_merge.add_argument("-o", "--output", help="Output filename", type=str, required=True)

    args = parser.parse_args(sys.argv)
    if (args.command == "count"): __count_main(args)
    elif (args.command == "split"): __split_main(args)
    elif (args.command == "filter"): __filter_main(args)
    elif (args.command == "names"): __names_main(args)
    elif (args.command == "merge"): __merge_main(args)
    else: sys.stderr.write("-h to list available subcommands\n")