"""The C sums and unpacker, built for the PC. Run: sh tests/run.sh"""
import ctypes
import datetime
import sys

sys.path.insert(0, 'tools')
import gen

lib = ctypes.CDLL(sys.argv[1])

for name, _, image in gen.pictures():
    data = open(f'resources/phrases/{name}.bin', 'rb').read()
    out = ctypes.create_string_buffer(20 * image.height)
    lib.unpack(data, ctypes.c_size_t(len(data)), out, 20, image.height)
    assert out.raw == b''.join(gen.rows(image)), f'{name} differs'


def phrase(hour, minute, quarters):
    step, spoken = ctypes.c_int(), ctypes.c_int()
    lib.logic_phrase(hour, minute, quarters, ctypes.byref(step), ctypes.byref(spoken))
    return ' '.join(t.format(gen.HOURS[spoken.value]) for t in gen.STEPS[step.value])


assert phrase(18, 8, False) == 'tien over zes'
assert phrase(14, 53, True) == 'drie uur' == phrase(15, 7, True)
assert phrase(15, 8, True) == 'kwart over drie' == phrase(15, 22, True)
assert phrase(15, 23, True) == 'half vier'
assert phrase(15, 38, True) == 'kwart voor vier'
assert phrase(23, 55, True) == 'twaalf uur'
assert [lib.logic_parts(m, True) for m in (53, 55, 0, 5, 7, 8)] == [1, 3, 8, 13, 15, 1]
assert [lib.logic_parts(m, False) for m in (8, 10, 12, 13)] == [1, 3, 5, 1]

today = datetime.date(2026, 12, 8)
for ahead in (0, 1, 17, 24, 365, 400, 999):
    d = today + datetime.timedelta(ahead)
    assert lib.logic_days_left(today.year, today.month, today.day,
                               int(d.strftime('%Y%m%d'))) == ahead
assert lib.logic_days_left(2026, 12, 8, 0) == -1
assert lib.logic_days_left(2026, 12, 8, 20261207) == -1
assert lib.logic_days_left(2028, 2, 28, 20280301) == 2

lib.logic_moon.argtypes = [ctypes.c_longlong]
for when, expected in ((datetime.datetime(2025, 1, 13, 22, 27), 500),      # full moon
                       (datetime.datetime(2025, 1, 29, 12, 36), 0)):       # new moon
    age = lib.logic_moon(int(when.replace(tzinfo=datetime.timezone.utc).timestamp()))
    assert min(abs(age - expected), 1000 - abs(age - expected)) < 25, (when, age)
print('all tests pass')
