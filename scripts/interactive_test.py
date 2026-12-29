"""Never accept a prefix of an in-flight QEMU measurement."""
from interactive import completed_orbit

if __name__ == '__main__':
    for count in (1, 249, 1000):
        for eol in ('\n', '\r\n'):
            row = f'USER pid=33 Orbit end frames={count} elapsed=4010 render=1220 max=11 performance=0{eol}'
            for cut in range(len(row)):
                assert not completed_orbit(row[:cut])
            assert int(completed_orbit('Orbit begin\n' + row + 'next')[1]) == count
            assert not completed_orbit(row.replace('elapsed=4010', 'elapsed='))
            assert not completed_orbit(row.replace('max=11', 'max=-1'))
    print('PASS incomplete serial lines, digit boundaries, malformed records and complete orbits')
