#!/usr/bin/env python3
"""Fail when an engine include defines a name a converted port's shim also defines.

Why this exists. The engine ships BGT compatibility includes, and the converter lane ships a shim beside
each converted port for the BGT names the engine did not have. When the engine later adds one of those
names, every port carrying the shim stops compiling with "A function with the same name and parameters
already exists". It happened twice in two days: number_to_hex_string on 31 December 2026, and
list_sound_devices plus open_sound_device on 1 January 2027, which broke twelve ports at once. The error
is cheap to fix and expensive to notice, because nothing in the engine's own CI compiles a converted port.

How it works. build/bgt_shim_names.txt lists every function, class, enum and interface the shims define,
one name per line, generated from a checkout of the ports tree. This script reads the engine's includes,
collects the same kind of names, and fails if a name appears on both sides. A name is compared without its
parameters, which is stricter than the compiler: an overload would be reported as well, and a deliberate
overload is rare enough that a person should see it.

build/bgt_shim_collisions_accepted.txt holds the names that collide today and are settled - the engine
keeps the name, the shims give way - so the check fails only on a new collision.

Usage:
    python3 build/check_bgt_shim_collisions.py                 # check the tree this script lives in
    python3 build/check_bgt_shim_collisions.py --emit-ports DIR # regenerate the name list from a ports checkout

To regenerate after the converter lane trims a shim: run --emit-ports against the ports tree and commit
the file. The list only has to be current enough to catch the engine's next addition, and a stale entry
costs nothing but a false pass for that one name.
"""
import argparse
import os
import re
import sys

# A definition at the start of a line: return type, then the name, then the parameter list. Indented
# lines are inside a function or class and are not global names. Comments and preprocessor lines are
# skipped. The return type may carry shared, const and a handle or array suffix.
DEFINITION = re.compile(
    r'^(?:shared\s+|private\s+|protected\s+)*(?:const\s+)?[A-Za-z_][\w:<>\[\]@, ]*?\s+([A-Za-z_]\w*)\s*\([^;]*\)\s*(?:const\s*)?(?:\{.*\}|\{)?\s*$')
TYPE_DEFINITION = re.compile(r'^(?:shared\s+)?(?:class|interface|enum|mixin class)\s+([A-Za-z_]\w*)')


def names_in_file(path):
    found = set()
    with open(path, encoding='utf-8', errors='replace') as handle:
        for line in handle:
            if not line or line[0] in ' \t/#*':
                continue
            line = line.rstrip()
            match = DEFINITION.match(line) or TYPE_DEFINITION.match(line)
            if match:
                found.add(match.group(1))
    return found


def names_in_dir(directory, pattern=None):
    found = set()
    for root, dirs, files in os.walk(directory):
        dirs[:] = [d for d in dirs if d != '.git']
        for name in files:
            if not name.endswith('.nvgt'):
                continue
            if pattern and not pattern(name):
                continue
            found |= names_in_file(os.path.join(root, name))
    return found


def read_list(path):
    if not os.path.exists(path):
        return []
    names = []
    with open(path, encoding='utf-8') as handle:
        for line in handle:
            line = line.split('#', 1)[0].strip()
            if line:
                names.append(line)
    return names


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--emit-ports', metavar='DIR', help='regenerate the shim name list from a ports checkout')
    parser.add_argument('--out', default='build/bgt_shim_names.txt', help='where the generated list goes')
    parser.add_argument('--includes', default='release/include', help='the engine include directory to check')
    parser.add_argument('--shim-names', default='build/bgt_shim_names.txt', help='the list of shim defined names')
    parser.add_argument('--accepted', default='build/bgt_shim_collisions_accepted.txt', help='collisions already settled')
    args = parser.parse_args()

    if args.emit_ports:
        # Only the files the converter adds beside a port are of interest: anything with shim in its name.
        shim = names_in_dir(args.emit_ports, lambda n: 'shim' in n.lower())
        if not shim:
            print('no shim files found under ' + args.emit_ports, file=sys.stderr)
            return 1
        with open(args.out, 'w', encoding='utf-8') as handle:
            handle.write('# Names the converted ports\' shims define, one per line, generated from a ports checkout.\n')
            handle.write('# Regenerate with: python3 build/check_bgt_shim_collisions.py --emit-ports <ports tree>\n')
            handle.write('# The engine must not define any of these: a port carrying the shim would stop compiling.\n')
            for name in sorted(shim):
                handle.write(name + '\n')
        print('wrote ' + str(len(shim)) + ' names to ' + args.out)
        return 0

    shim = set(read_list(args.shim_names))
    accepted = set(read_list(args.accepted))
    if not shim:
        print('the shim name list at ' + args.shim_names + ' is empty, so this check would pass on anything', file=sys.stderr)
        return 1
    engine = names_in_dir(args.includes)
    collisions = sorted((engine & shim) - accepted)
    if collisions:
        print('these names are defined by an engine include and by a converted port\'s shim:', file=sys.stderr)
        for name in collisions:
            print('  ' + name, file=sys.stderr)
        print('', file=sys.stderr)
        print('A port carrying that shim will not compile: "A function with the same name and parameters already', file=sys.stderr)
        print('exists". Either the engine does not need the name, or the shims give way and the converter stops', file=sys.stderr)
        print('emitting it - and if it is settled that way, add it to ' + args.accepted + ' with the reason.', file=sys.stderr)
        return 1
    settled = sorted((engine & shim) & accepted)
    print(str(len(engine)) + ' names in the engine includes, ' + str(len(shim)) + ' in the shim list, no new collisions')
    if settled:
        print('still colliding but accepted, waiting on the shims to be trimmed: ' + ', '.join(settled))
    return 0


if __name__ == '__main__':
    sys.exit(main())
