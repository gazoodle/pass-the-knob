# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Exercise the actual WebAssembly packs through tools/sim.cpp, including seat privacy."""
import json
import subprocess
import tarfile
from pathlib import Path

root = Path(__file__).resolve().parents[3]
out = root / 'build/tv-night'


def send(*commands):
    print(*commands, "sync", sep="\n", file=sim.stdin, flush=True)
    for line in sim.stdout:
        if line == 'synced\n':
            return
        if line.startswith('send '):
            _, phone, msg = line.split(' ', 2)
            packet = json.loads(msg)
            if 'game' in packet:
                state[int(phone)] = packet['game']
    raise AssertionError("Simulator stopped")


for game in ['ping', 'scrap']:
    pack = out / (game + '.pack')
    with tarfile.open(pack) as archive:
        entries = {m.name.removeprefix('./') for m in archive}
        assert {'game.wasm', 'art', 'title', 'version', 'index', 'web/index.html.gz', 'web/stage.html.gz', 'web/how.txt'} <= entries
        assert not any('server.mjs' in f or f.startswith('web/kit/') for f in entries)
    assert not (root / 'games' / game / 'title').exists()
    state = {}
    with subprocess.Popen([root / 'build/tv-night-test/sim', '--seed', '4', '-', 'console.pack=' + str(root / 'build/packs/console.pack'),
                           'games/' + pack.name + '=' + str(pack)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as sim:
        send('time 30000','open','say 1 join Mabel','open','say 2 join George','tap 180 180',
             'say 1 game join','say 2 game join','tap 180 245')
        a = state[1]
        assert a['crew'] == [0,1]
        if game == 'ping':
            prefix = ' game ' + str(a['voyage']) + ' '
            def play(phone, action):
                send('say ' + str(phone) + prefix + action)
            play(2, 'ping')
            assert not any(state[1]['targets'])
            play(1, 'ping')
            targets = state[1]['targets']
            assert all(targets)
            send('time 33001')
            assert not any(state[1]['targets'])
            play(1, 'ping')
            play(2, 'grab')
            send('time 35002')
            assert state[1]['phase'] == 'eye'
            play(1, 'right')
            play(2, 'grab')
            assert state[1]['hull'] == 2
            send('time 40203')
            time = 40203
            for target in targets:
                for axis, phone, lower, higher in [('x',1,'left','right'),('y',2,'up','down')]:
                    delta = target[axis] - state[1][axis]
                    for _ in range(abs(delta)):
                        play(phone, higher if delta > 0 else lower)
                play(2, 'grab')
                if state[1]['phase']=='warning':
                    time += 7300
                    send('time '+str(time))
            assert len(state[1]['cargo'])==4
            play(2, 'surface')
            assert state[1]['won']
        else:
            assert a['me'] != state[2]['me']
            prefix = str(a['match'])+' 1 '
            send('say 1 game '+prefix+'9876','say 1 game '+prefix+'1x2')
            assert not state[1]['locked']
            send('say 1 game '+prefix+'987')
            assert state[2]['locked']==[a['me']] and 'next' not in state[2]
            send('say 1 game '+prefix+'111','say 2 game '+prefix+'645')
            assert state[2]['next'][a['me']]==9
            send('time 33000')
            assert state[1]['step']==1
            send('time 38000','say 1 game '+prefix+'123')
            assert state[1]['round']==2 and not state[1]['locked']
            send('time 800000')
            assert state[1]['phase']=='end'
        send('tap 180 245')
        assert not state[1]['crew']
        print(game, 'passed')
