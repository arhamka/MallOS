"""Check the restart oracle independently of a wall-clock deployment."""
from reliability import validate_core


def check():
    window=("Core stale node=6\nCore stats online=4 sessions=5 stale=1 success=5\n"
            "Core offline node=6\nCore online node=6\n")
    healthy="Core stats online=5 sessions=5 stale=0 success=6 failures=0\n"
    assert validate_core(healthy,window,healthy)==1
    for bad in ("Core stale node=4", "Core recovered node=6", "stale=1 ",
                "journal_errors=1", "failures=2", "Gateway challenge sent",
                "Gateway device=10 event=20 health=3 ", "MallDB rejected",
                "command rejected"):
        for triple in ((bad,window,healthy),(healthy,window+bad,healthy),(healthy,window,bad)):
            try:
                validate_core(*triple)
            except AssertionError:
                continue
            raise AssertionError(triple)
    for altered in (window.replace("node=6","node=5"),window.replace("stale=1","stale=2"),
                    window.split("Core online")[0],window+window):
        try:
            validate_core(healthy,altered,healthy)
        except AssertionError:
            continue
        raise AssertionError(altered)
    print("PASS expected WS-06 outage and 31 rejected fault or sequence mutations")


if __name__=="__main__":
    check()
