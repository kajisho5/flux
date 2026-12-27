"""R10 finite model, standard library only. No timing or product code."""
from itertools import product


def partitions(tables, present):
    # Start with a single class. Each observed input can split a class.
    labels = [0] * len(tables)
    for x in present:
        group = {}
        for i, table in enumerate(tables):
            key = labels[i], table[x]
            labels[i] = group.setdefault(key, len(group))
    return labels


def check():
    values = range(3)
    presets = range(3)
    functions = list(product(range(2), repeat=len(values)))
    cases = skips = stale = 0
    for tables in product(functions, repeat=len(presets)):
        for mask in range(1, 1 << len(values)):
            present = [x for x in values if mask & (1 << x)]
            # Compute the oracle independently on an ordered block with repeats.
            block = present[::-1] + present
            outputs = [tuple(f[x] for x in block) for f in tables]
            labels = partitions(tables, present)
            for old, new in product(presets, repeat=2):
                changed = sum(1 << x for x in values if tables[old][x] != tables[new][x])
                reuse = labels[old] == labels[new]
                if reuse != (outputs[old] == outputs[new]) or reuse != (changed & mask == 0):
                    raise AssertionError((tables, mask, old, new))
                cases += 1
                skips += reuse
                # Negative control: silently introduce one previously absent input.
                if reuse and any(tables[old][x] != tables[new][x] for x in values
                                 if x not in present):
                    stale += 1
    if cases != 512 * 7 * 9 or not stale:
        raise AssertionError((cases, stale))
    print(f"checks={cases} mismatches=0 reuse_including_identity={skips}")
    print(f"negative_control_stale_summary_has_counterexample={stale}")
    for k in (2, 4, 8, 16, 32, 64):
        print(f"k={k} pair_bits={k*(k-1)//2} label_bits={k*(k-1).bit_length()} presence_bits=256")


if __name__ == "__main__":
    check()
