"""Checks that the menus and the final check always agree, and that bad input never crashes the engine.

    python tests/test_engine.py        (build the engine first)
"""
import json, os, random, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, 'build', 'pc_architect' + ('.exe' if os.name == 'nt' else ''))
DATA = os.path.join(ROOT, 'data')


def run(*args):
    r = subprocess.run([EXE, '--data', DATA, *map(str, args)], capture_output=True, text=True, timeout=10)
    assert r.returncode in (0, 1, 3), f'engine crashed ({r.returncode}) on {args}: {r.stderr}'
    return json.loads(r.stdout)


def random_builds(n, rng):
    """Pick a random unlocked part at every step: the final check must say it's fine."""
    for _ in range(n):
        ids = []
        for step in range(1, 9):
            parts = [p for p in run('options', step, *ids)['parts'] if not p['locked']]
            assert parts, f'no part fits at step {step} after {ids}'
            ids.append(rng.choice(parts)['id'])
        result = run('evaluate', *ids)
        assert result['ok'] and result['complete'], f'menus allowed {ids} but the check says {result["problems"]}'
        for s in result['suggestions']:            # applying a suggestion must keep the build valid
            if s['step'] >= 0:
                swapped = ids.copy(); swapped[s['step']] = s['partId']
                assert run('evaluate', *swapped)['ok'], f'suggestion broke the build: {s["title"]} on {ids}'


def locked_parts_fail(n, rng):
    """Forcing a locked part in must always be reported as a problem."""
    hits = 0
    for _ in range(n):
        ids = []
        for step in range(1, 9):
            parts = run('options', step, *ids)['parts']
            locked = [p for p in parts if p['locked']]
            if locked and rng.random() < 0.3:
                bad = ids + [rng.choice(locked)['id']]
                assert not run('evaluate', *bad)['ok'], f'locked part passed the check: {bad}'
                hits += 1
            ids.append(rng.choice([p for p in parts if not p['locked']])['id'])
    return hits


def bad_input():
    assert 'error' in run('evaluate', 'abc')
    assert 'error' in run('evaluate', 999)
    assert 'error' in run('options', 0)
    assert 'error' in run('options', 3, 1)
    assert 'error' in run('nonsense')


if __name__ == '__main__':
    rng = random.Random(42)
    bad_input()
    random_builds(300, rng)
    hits = locked_parts_fail(150, rng)
    print(f'OK: 300 random builds valid, {hits} locked parts correctly rejected, bad input handled')
