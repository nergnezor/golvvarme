"""Private LAN collector. One sample per minute, seven days' retention."""
import datetime
import json
import os
import sqlite3
import time
import urllib.request
from pathlib import Path

def collect(db, status, now):
    if len(status['zones']) != 5 or status['ageMs'] >= 25000:
        raise ValueError('Stale or incomplete sample')
    with db:
        db.execute('CREATE TABLE IF NOT EXISTS samples(t INTEGER, zone INTEGER, c REAL, target REAL, valve INTEGER, pump INTEGER, armed INTEGER, PRIMARY KEY(t,zone))')
        for i,z in enumerate(status['zones'],1):
            db.execute('INSERT OR REPLACE INTO samples VALUES(?,?,?,?,?,?,?)',
                       (now,i,z['c'],z['target'],z['valve'],status['pump'],status['armed']))
        db.execute('DELETE FROM samples WHERE t < ?', (now-7*86400,))

def run():
    os.umask(0o077)
    base = 'http://' + os.environ['FLOOR_HOST']
    auth = urllib.request.HTTPPasswordMgrWithDefaultRealm()
    auth.add_password(None, base, 'admin', os.environ['FLOOR_ADMIN'])
    client = urllib.request.build_opener(urllib.request.ProxyHandler({}), urllib.request.HTTPDigestAuthHandler(auth))
    db = sqlite3.connect(Path(__file__).with_name('history.sqlite'))
    while True:
        try:
            with client.open(base+'/api/status',timeout=6) as response:
                status = json.load(response)
            collect(db,status,int(time.time()))
            faults = [i for i,z in enumerate(status['zones'],1) if z['valid'] < 2]
            if faults or not status['armed']:
                print(datetime.datetime.now().isoformat(), 'Kontrollera zoner', faults, 'Drift', status['armed'],flush=True)
        except (OSError,ValueError,KeyError,sqlite3.Error) as error:
            print(datetime.datetime.now().isoformat(),type(error).__name__,flush=True)
        time.sleep(60)

if __name__ == '__main__':
    run()
