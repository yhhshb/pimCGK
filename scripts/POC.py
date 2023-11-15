import random
import itertools
import mutate

def levenshtein_distance(s1, s2):
    if len(s1) > len(s2):
        s1, s2 = s2, s1

    distances = range(len(s1) + 1)
    for i2, c2 in enumerate(s2):
        distances_ = [i2+1]
        for i1, c1 in enumerate(s1):
            if c1 == c2:
                distances_.append(distances[i1])
            else:
                distances_.append(1 + min((distances[i1], distances[i1 + 1], distances_[-1])))
        distances = distances_
    return distances[-1]

def embedding_2N(s: str, r: dict) -> str:
    embedded = list()
    j = 0
    for i in range(len(s)):
        c = s[i]
        if r[c][j]:
            embedded.append(c)
            j += 1
        embedded.append(c)
        j += 1
    return ''.join(embedded)

def embedding_3N(s: str, r: dict) -> str:
    embedding_size = len(r['A'])
    assert embedding_size >= 3 * len(s)
    embedding = list()
    j = 0
    i = 0
    while i < embedding_size and j < len(s):
        c = s[j]
        embedding.append(c)
        j += 1 if r[c][i] else 0 
        i += 1
    return ''.join(embedding)

# def embedding_2N_fast(original: str, mutated: str, r: dict) -> int:
#     distance = 0
#     idxo = 0
#     idxm = 0
#     ro = 0
#     rm = 0
#     doubling_original = False
#     doubling_mutated = False
#     embo = list()
#     embm = list()
#     co = cm = 'N'
#     while (idxo != len(original) or idxm != len(mutated)) and (co != '\0' or cm != '\0'):
#         co = original[idxo] if idxo < len(original) else '\0'
#         cm =  mutated[idxm] if idxm < len(mutated)  else '\0'
#         # embo.append(co)
#         # embm.append(cm)
#         distance += 1 if co != cm else 0
#         if co != '\0':
#             if not r[co][ro]: # if not doubling then increment index over sequence to next char
#                 idxo += 1
#                 ro += 1
#             elif doubling_original:
#                 doubling_original = False
#                 idxo += 1 # next char in sequence
#                 ro += 2 # skip the two inserted chars in the embedding
#             else: 
#                 doubling_original = True
#         # do the same thing for mutated sequence
#         if cm != '\0':
#             if not r[cm][rm]:
#                 idxm += 1
#                 rm += 1
#             elif doubling_mutated:
#                 doubling_mutated = False
#                 idxm += 1
#                 rm += 2
#             else:
#                 doubling_mutated = True
#     # print(''.join(embo))
#     # print(''.join(embm))
#     return distance

def embedding_2N_fast(original: str, mutated: str, r: dict) -> int:
    distance = 0
    idxo = 0
    idxm = 0
    ro = 0
    rm = 0
    doubling_original = False
    doubling_mutated = False
    embo = list()
    embm = list()
    co = cm = 'N'
    while (idxo != len(original) or idxm != len(mutated)) and (co != '\0' or cm != '\0'):
        co = original[idxo] if idxo < len(original) else '\0'
        cm =  mutated[idxm] if idxm < len(mutated)  else '\0'
        # embo.append(co)
        # embm.append(cm)
        distance += 1 if co != cm else 0

        if co != '\0':
            if doubling_original:
                doubling_original = False
                idxo += 1 # next char in sequence
                ro += 2 # skip the two inserted chars in the embedding
            else:
                if r[co][ro]:
                    doubling_original = True
                else: 
                    idxo += 1
                    ro += 1
                
        # do the same thing for mutated sequence
        if cm != '\0':
            if doubling_mutated:
                doubling_mutated = False
                idxm += 1
                rm += 2
            else:
                if r[cm][rm]:
                    doubling_mutated = True
                else:
                    idxm += 1
                    rm += 1
    # print(''.join(embo))
    # print(''.join(embm))
    return distance

def embedding_3N_fast(original: str, mutated: str, r: dict) -> int:
    embedding_size = len(r['A'])
    distance = 0
    i = 0
    idxo = 0
    idxm = 0
    co = cm = 'N'
    while(i < embedding_size and (co != '\0' or cm != '\0')):
        if idxo < len(original): co = original[idxo]
        else: co = '\0'
        if idxm < len(mutated): cm = mutated[idxm]
        else: cm = '\0'
        if co != cm: distance += 1
        if co != '\0' and r[co][i]: idxo += 1
        if cm != '\0' and r[cm][i]: idxm += 1
        i += 1
    return distance


def hamming(a: str, b: str) -> int:
    distance = 0
    for a, b in itertools.zip_longest(a, b):
        if a != b: distance += 1
    return distance

def get_rnd_matrix(sequence_length: int, multiplier: int) -> dict:
    rnd_matrix = dict()
    for key in "ACGT":
        rnd_matrix[key] = [random.randint(0, 1) for _ in range(multiplier * sequence_length)]
    return rnd_matrix

def test_2N_fast_correctness(seed: int, sequence_length: int, mutation_rate: float, indel_fraction: float, extension_probability: float):
    # print("{},{},{},{}".format(seed, mutation_rate, indel_fraction, extension_probability))
    random.seed(seed)
    original = ''.join(random.choice('ACTG') for _ in range(sequence_length))
    mutated = mutate.mutate(original, mutation_rate, indel_fraction, extension_probability)[0]
    rnd_2N_matrix = get_rnd_matrix(max(len(original), len(mutated)), 2)
    embed_orig = embedding_2N(original, rnd_2N_matrix)
    embed_mutd = embedding_2N(mutated, rnd_2N_matrix)
    slow_dist = hamming(embed_orig, embed_mutd)
    fast_dist = embedding_2N_fast(original, mutated, rnd_2N_matrix)
    if slow_dist != fast_dist:
        print(original)
        print(mutated)
        print(embed_orig)
        print(embed_mutd)
        print(levenshtein_distance(original, mutated))
        print(slow_dist)
        print(fast_dist)
        print(rnd_2N_matrix)
        raise RuntimeError("Check failed")
    
def test_3N_fast_correctness(seed: int, sequence_length: int, mutation_rate: float, indel_fraction: float, extension_probability: float):
    # print("{},{},{},{}".format(seed, mutation_rate, indel_fraction, extension_probability))
    random.seed(seed)
    original = ''.join(random.choice('ACTG') for _ in range(sequence_length))
    mutated = mutate.mutate(original, mutation_rate, indel_fraction, extension_probability)[0]
    rnd_3N_matrix = get_rnd_matrix(max(len(original), len(mutated)), 3)
    embed_orig = embedding_3N(original, rnd_3N_matrix)
    embed_mutd = embedding_3N(mutated, rnd_3N_matrix)
    slow_dist = hamming(embed_orig, embed_mutd)
    fast_dist = embedding_3N_fast(original, mutated, rnd_3N_matrix)
    if slow_dist != fast_dist:
        print(original)
        print(mutated)
        print(embed_orig)
        print(embed_mutd)
        print(levenshtein_distance(original, mutated))
        print(slow_dist)
        print(fast_dist)
        print(rnd_3N_matrix)
        raise RuntimeError("Check failed")

if __name__ == "__main__":
    seed = 42
    seq_len = 50
    mr = 0.2
    ir = 0.5
    ep = 0.1
    for mr in range(0, 100, 5):
        test_2N_fast_correctness(mr, seq_len, mr/100, ir, ep)
        test_3N_fast_correctness(mr, seq_len, mr/100, ir, ep)
    print("Everything is OK")
    