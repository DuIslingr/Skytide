#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Contact shadows for Xenoblade Chronicles 2: a second copy of your own converted lighting shaders with one step added.

  contact_shadows.py <spirv folder> <output folder> [--strength 0.65] [--length 0.08]

The game's shadow maps are too coarse for the small shadows where things touch: feet on the ground, straps on armour, grass. Its sixteen
lighting shaders already hold what such a shadow needs - the depth of the whole picture, the surface's direction, the direction to the sun -
and each reads the sun's shadow exactly once. Behind that read this adds a walk of 24 short steps from the surface towards the sun through
the depth picture; where something is in front, the sun's light gets weaker. No other pass, no other buffer.

Nothing of the game is in this file, and nothing is guessed: a shader that does not have exactly the form described in patch() is left out
and named. The walk's lengths and tolerances are those of the lighting add-on of xc2-ns2-recomp (pbr_contact_shadows.comp)."""
import argparse
import os
import struct
import sys

# The lighting shaders, and the part of the shadow picture each uses: characters have their own.
SHADERS = {h: 0 for h in ('a82946af5a3b8169', 'a598f83fdbb43038', '9fbe21cdf65c9170', 'd6ec10f026f90a5a', 'fbf88d68753f0be2', 'cbf4f58f38db7955',
                          '5fe69a352cf0582d', 'a5b6997d6da2b515', 'c5416d15c2f57198', 'de2e3cb4eb897fef', '2babdef49820bc6d', '3046a2a519f31d8e',
                          'fbb6e0044d333921', '1d852b44387647cd')}
SHADERS.update({'90e329a8dc398009': 2, '0af7a514ab306999': 2})
DEPTH, NORMAL, SHADOW, LIGHT = 'fp_t_tcb_E', 'fp_t_tcb_C', 'fp_t_tcb_18', 'fp_c3'
SUN_ROW = 15                    # of LIGHT: the direction to the sun, seen from the camera
STEPS = 24
JITTER = 0.5                    # of a step, from pixel to pixel: turns bands into a fine grain


def visibility(m, uv, ray, pixels, size, pixel, strength, length):
    """How much of the sun a pixel sees, 0..1. m does the arithmetic: Code writes SPIR-V, the test counts with it.
    pixels: how many pixels one unit of slope is; size: the size of a pixel in uv; pixel: its place on the screen."""
    def dot(a, b):
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]

    def smooth(lo, hi, x):
        t = m.clamp((x - lo) / (hi - lo), 0.0, 1.0)
        return t * t * (3.0 - 2.0 * t)

    def depth(at):              # metres, as the game packs them
        t = m.sample(DEPTH, at)
        return t[2] * 8128.125 + t[1] * 31.875 + t[0] * 0.125

    dist = depth(uv)
    slope = [ray[0] / -ray[2], ray[1] / -ray[2]]            # sideways per metre away from the camera
    here = [slope[0] * dist, slope[1] * dist, -dist]
    g = m.sample(NORMAL, uv)
    nx, ny = g[0] * 2.0 - 1.0, g[1] * 2.0 - 1.0
    flat = nx * nx + ny * ny
    nz = m.sqrt(m.abs(1.0 - flat)) * (g[3] * 2.0 - 1.0)
    unit = 1.0 / m.sqrt(m.max(flat + nz * nz, 1e-8))
    normal = [nx * unit, ny * unit, nz * unit]
    sun = m.light(SUN_ROW)
    facing = dot(normal, sun)

    lift = 0.012 * m.clamp(dist * 0.1, 0.2, 3.5)
    start = [here[k] + normal[k] * lift for k in range(3)]
    reach = m.clamp(length * 1.35 * dist, 0.12, 8.0)
    noise = m.fract(52.9829189 * m.fract(pixel[0] * 0.06711056 + pixel[1] * 0.00583715))
    away = 1.0 + 0.6 * (1.0 - facing)
    hidden = m.const(0.0)
    for i in range(STEPS):
        u = (i + 1.0 - JITTER * noise) / STEPS
        t = u * (0.45 + 0.55 * u)
        go = t * reach
        p = [start[k] + sun[k] * go for k in range(3)]
        far = m.max(-p[2], 0.01)
        # whole pixels only: a smooth read at an object's edge gives a depth between it and what is behind it, where nothing is
        at = [uv[k] + m.round((p[k] / far - slope[k]) * pixels[k]) * size[k] for k in range(2)]
        behind = far - depth(at)                            # how far this step is behind what the picture shows there
        thick = 0.35 * (0.30 + 0.055 * far) * (0.65 + 0.60 * t)
        least = (0.010 + 0.0022 * far) * away
        hit = smooth(least, least + 0.035, behind) * (1.0 - smooth(thick * 0.55, thick, behind)) * (1.0 - smooth(0.6, 1.0, t))
        inside = m.all([m.gt(at[0], 0.002), m.lt(at[0], 0.998), m.gt(at[1], 0.002), m.lt(at[1], 0.998), m.gt(-p[2], 0.01), m.gt(thick, least)])
        hidden = m.max(hidden, m.pick(inside, hit, 0.0))
    fade = smooth(0.01, 0.18, facing) * (1.0 - smooth(180.0, 900.0, dist))
    return 1.0 - m.clamp(hidden * fade * strength, 0.0, 1.0)


class Refused(Exception):
    pass


class Value:
    """A float in the shader being written."""
    def __init__(self, code, ident):
        self.code, self.id = code, ident

    def _op(op, swap=False):
        def f(self, other):
            a, b = self.id, self.code.of(other)
            return self.code.emit(op, b, a) if swap else self.code.emit(op, a, b)
        return f
    __add__ = __radd__ = _op(129)
    __mul__ = __rmul__ = _op(133)
    __sub__, __rsub__ = _op(131), _op(131, True)
    __truediv__, __rtruediv__ = _op(136), _op(136, True)

    def __neg__(self):
        return self.code.emit(127, self.id)


class Code:
    """The arithmetic of visibility() as SPIR-V instructions."""
    def __init__(self, s, sun_var):
        self.s, self.words, self.sun_var, self.numbers = s, [], sun_var, {}

    def add(self, op, *args):
        self.words += [(len(args) + 1) << 16 | op, *args]

    def raw(self, op, kind, *args):
        r = self.s.new()
        self.add(op, kind, r, *args)
        return r

    def emit(self, op, *args):
        return Value(self, self.raw(op, self.s.f32, *args))

    def of(self, x):
        return x.id if isinstance(x, Value) else self.s.number(float(x))

    def const(self, x):
        return Value(self, self.of(x))

    def ext(self, n, *args):
        return self.emit(12, self.s.glsl, n, *map(self.of, args))

    def round(self, a): return self.ext(2, a)
    def abs(self, a): return self.ext(4, a)
    def fract(self, a): return self.ext(10, a)
    def sqrt(self, a): return self.ext(31, a)
    def max(self, a, b): return self.ext(40, a, b)
    def clamp(self, a, lo, hi): return self.ext(43, a, lo, hi)
    def gt(self, a, b): return self.raw(186, self.s.boolean, self.of(a), self.of(b))
    def lt(self, a, b): return self.raw(184, self.s.boolean, self.of(a), self.of(b))
    def pick(self, c, a, b): return self.emit(169, c, self.of(a), self.of(b))

    def all(self, conditions):
        r = conditions[0]
        for c in conditions[1:]:
            r = self.raw(167, self.s.boolean, r, c)
        return r

    def parts(self, vector, n):
        return [self.emit(81, vector, k) for k in range(n)]

    def sample(self, name, at):         # level 0, so it may stand anywhere
        kind, var = self.s.textures[name]
        image = self.raw(61, kind, var)
        return self.parts(self.raw(88, self.s.vec4, image, self.raw(80, self.s.vec2, *map(self.of, at)), 2, self.s.number(0.0)), 4)

    def light(self, row):
        out = []
        for k in range(3):
            p = self.raw(65, self.s.light_ptr, self.sun_var, self.s.integer(0), self.s.integer(row), self.s.integer(k))
            out.append(self.emit(61, p))
        return out


class Shader:
    def __init__(self, data):
        if len(data) < 20 or len(data) % 4:
            raise Refused('no SPIR-V')
        self.w = list(struct.unpack('<%dI' % (len(data) // 4), data))
        if self.w[0] != 0x07230203:
            raise Refused('no SPIR-V')
        self.bound = self.w[3]
        self.ops = []
        i = 5
        while i < len(self.w):
            n = self.w[i] >> 16
            if not n or i + n > len(self.w):
                raise Refused('broken SPIR-V')
            self.ops.append(self.w[i:i + n])
            i += n
        self.extra = []                 # new types and constants
        self.numbers, self.integers = {}, {}

    def new(self):
        self.bound += 1
        return self.bound - 1

    def every(self, op):
        return [o for o in self.ops if o[0] & 0xffff == op]

    def one(self, what, found):
        if len(found) != 1:
            raise Refused('%d x %s' % (len(found), what))
        return found[0]

    def number(self, x):
        if x not in self.numbers:
            self.numbers[x] = self.new()
            self.extra.append([4 << 16 | 43, self.f32, self.numbers[x], struct.unpack('<I', struct.pack('<f', x))[0]])
        return self.numbers[x]

    def integer(self, x):
        if x not in self.integers:
            self.integers[x] = self.new()
            self.extra.append([4 << 16 | 43, self.i32, self.integers[x], x])
        return self.integers[x]

    def kind(self, op, *args):
        """The id of a type; made when the shader has none."""
        for o in self.every(op) + [o for o in self.extra if o[0] & 0xffff == op]:
            if o[2:] == list(args):
                return o[1]
        r = self.new()
        self.extra.append([(2 + len(args)) << 16 | op, r, *args])
        return r


def text(words):
    return struct.pack('<%dI' % len(words), *words).split(b'\0')[0].decode('utf-8', 'replace')


def patch(data, part, strength, length):
    s = Shader(data)
    names = {text(o[2:]): o[1] for o in s.every(5)}
    entry = s.one('entry point', s.every(15))
    if entry[1] != 4:
        raise Refused('no fragment shader')
    s.f32 = s.one('float type', [o for o in s.every(22) if o[2] == 32])[1]
    s.i32 = s.one('int type', [o for o in s.every(21) if o[2:] == [32, 1]])[1]
    s.vec2, s.vec4, s.boolean = s.kind(23, s.f32, 2), s.kind(23, s.f32, 4), s.kind(20)
    s.glsl = s.one('GLSL.std.450', [o for o in s.every(11) if text(o[2:]) == 'GLSL.std.450'])[1]
    var_type = {o[2]: o[1] for o in s.every(59)}
    pointed = {o[1]: o[3] for o in s.every(32)}
    s.textures = {}
    for n in (DEPTH, NORMAL, SHADOW):
        if n not in names:
            raise Refused('no ' + n)
        s.textures[n] = (pointed[var_type[names[n]]], names[n])
    if LIGHT not in names:
        raise Refused('no ' + LIGHT)
    s.light_ptr = s.kind(32, 2, s.f32)
    # inputs: 0 = the place in the picture, 1 = the line from the camera through the pixel
    place = {o[1]: o[3] for o in s.every(71) if len(o) == 4 and o[2] == 30}
    built = {o[1]: o[3] for o in s.every(71) if len(o) == 4 and o[2] == 11}
    inputs = {o[2] for o in s.every(59) if o[3] == 1}
    at_uv = s.one('input 0', [v for v in inputs if place.get(v) == 0])
    at_ray = s.one('input 1', [v for v in inputs if place.get(v) == 1])
    at_pixel = s.one('pixel position', [v for v in inputs if built.get(v) == 15])
    in_f32 = s.kind(32, 1, s.f32)
    constant = {o[2]: o[3] for o in s.every(43)}
    bits = {struct.unpack('<I', struct.pack('<f', x))[0] for x in (8128.125, 31.875, 0.125)}
    if not bits <= set(constant.values()):
        raise Refused('another packing of the depth')
    rows = {constant.get(o[5]) for o in s.every(65) if len(o) == 7 and o[3] == names[LIGHT]}
    if not {13, SUN_ROW} <= rows:
        raise Refused('no direction to the sun')

    # the one read of the sun's shadow, and that only the expected part of it is used
    loads = {o[2] for o in s.every(61) if o[3] == names[SHADOW]}
    read = s.one('read of the sun\'s shadow', [o for o in s.ops if 86 < o[0] & 0xffff < 99 and o[3] in loads])
    if read[1] != s.vec4:
        raise Refused('the shadow is not four numbers')
    used, todo, seen = set(), [read[2]], set()
    while todo:
        v = todo.pop()
        if v in seen:
            continue
        seen.add(v)
        for o in s.ops:
            op = o[0] & 0xffff
            if op == 81 and o[3] == v and len(o) == 5:
                used.add(o[4])
            elif op == 79 and v in o[3:5] and o[5:] == [0, 1, 2, 3]:
                todo.append(o[2])
            elif op == 62 and o[2] == v:                                 # kept in a variable that is written once
                if sum(1 for x in s.every(62) if x[1] == o[1]) != 1:
                    raise Refused('the shadow is mixed with something else')
                todo += [x[2] for x in s.every(61) if x[3] == o[1]]
            elif op == 65 and o[3] in {x[1] for x in s.every(62) if x[2] == v}:
                raise Refused('the shadow is read in parts')
    # the parts are taken out one by one; what counts is which of them goes on
    alive = live_parts(s, seen)
    if alive != {part}:
        raise Refused('uses parts %s of the shadow, not %d' % (sorted(alive), part))

    # at the very start, where every pixel comes by: the inputs, and how the place changes with the line's slope
    head = Code(s, names[LIGHT])

    def load(var, k):
        return head.emit(61, head.raw(65, in_f32, var, s.integer(k)))
    uv, ray, pixel = [load(at_uv, k) for k in (0, 1)], [load(at_ray, k) for k in (0, 1, 2)], [load(at_pixel, k) for k in (0, 1)]
    size = [head.emit(207 + k, uv[k].id) for k in (0, 1)]
    pixels = [1.0 / head.emit(207 + k, (ray[k] / -ray[2]).id) for k in (0, 1)]
    given = [v.id for v in uv + ray + pixels + size + pixel]

    # the walk, as a function of its own
    kind = s.kind(33, s.f32, *[s.f32] * len(given))
    body = Code(s, names[LIGHT])
    walk = s.new()
    body.add(54, s.f32, walk, 0, kind)
    take = []
    for _ in given:
        take.append(Value(body, s.new()))
        body.add(55, s.f32, take[-1].id)
    body.add(248, s.new())
    seen_part = visibility(body, take[0:2], take[2:5], take[5:7], take[7:9], take[9:11], strength, length)
    body.add(254, seen_part.id)
    body.add(56)

    out, in_main, started, declared = [], False, False, False
    for o in s.ops:
        op = o[0] & 0xffff
        if op == 54 and not declared:
            out += [x for e in s.extra for x in e]
            declared = True
        if op == 54:
            in_main = o[2] == entry[2]
        if in_main and not started and op not in (54, 55, 248, 59, 8, 317):
            out += head.words
            started = True
        if o is read:
            plain, factor = s.new(), s.new()
            out += o[:2] + [plain] + o[3:]
            out += [(4 + len(given)) << 16 | 57, s.f32, factor, walk, *given]
            out += [5 << 16 | 142, s.vec4, read[2], plain, factor]
        else:
            out += o
    out += body.words
    head_words = s.w[:5]
    head_words[3] = s.bound
    return struct.pack('<%dI' % (len(head_words) + len(out)), *head_words, *out)


def live_parts(s, vectors):
    """Which parts of these vectors reach anything that matters: outputs, branches, calls."""
    made = {}
    wanted, stores = set(), {}
    variables = {o[2]: o[3] for o in s.every(59)}
    chains = {o[2]: o[3] for o in s.every(65)}
    ends = {62, 249, 250, 251, 252, 253, 254, 56, 54, 55, 248, 59, 246, 247}
    code = False
    for o in s.ops:
        op = o[0] & 0xffff
        code = code or op == 54
        if not code:
            continue
        if op == 62:
            base = chains.get(o[1], o[1])
            if variables.get(base) == 7:
                stores.setdefault(base, []).append(o[2])
            else:
                wanted.update(o[1:])
        elif op in (250, 251, 254):
            wanted.update(o[1:])
        elif op not in ends:
            made[o[2]] = o
            if op == 57:
                wanted.add(o[2])
    parts, todo, seen = set(), list(wanted), set()
    while todo:
        v = todo.pop()
        if v in seen:
            continue
        seen.add(v)
        if variables.get(v) == 7:
            todo += stores.get(v, [])
        o = made.get(v)
        if not o:
            continue
        if o[0] & 0xffff == 81 and o[3] in vectors:
            parts.add(o[4])
            continue
        todo += o[3:]
    return parts


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('spirv')
    p.add_argument('out')
    p.add_argument('--strength', type=float, default=0.65)
    p.add_argument('--length', type=float, default=0.08)
    a = p.parse_args()
    if not (0 < a.strength <= 1 and 0.01 <= a.length <= 0.4):
        p.error('strength is 0..1, length 0.01..0.4')
    os.makedirs(a.out, exist_ok=True)
    done = 0
    for h, part in SHADERS.items():
        target = os.path.join(a.out, h + '.spv')
        try:
            with open(os.path.join(a.spirv, h + '.spv'), 'rb') as f:
                new = patch(f.read(), part, a.strength, a.length)
        except (OSError, Refused) as e:
            print('contact shadows: %s left as it is: %s' % (h, e))
            if os.path.exists(target):
                os.remove(target)
            continue
        with open(target + '.new', 'wb') as f:
            f.write(new)
        os.replace(target + '.new', target)
        done += 1
    print('contact shadows: %d of %d lighting shaders' % (done, len(SHADERS)))
    return 0 if done else 1


if __name__ == '__main__':
    sys.exit(main())
