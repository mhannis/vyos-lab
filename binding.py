"""Run inside plugins.sh with an isolated graph and throwaway feed store."""
import json
import runpy
import subprocess
import time
from pathlib import Path
from vyos import ConfigError

apply = runpy.run_path('/usr/libexec/vyos/conf_mode/vpp_acl.py')['apply']
feed = '/var/lib/native-vpp-r2/lab-feed'
base = {'interface': {'eth5': {'input': {'acl_tag': {'1': {'tag_name': 'LABLAN'}}}}}}
rules = {}
for i, prefix in enumerate(['192.0.2.1/32', '192.0.2.2/32', '192.0.2.3/32', '0.0.0.0/0', '::/0']):
    rules[str(i + 1)] = dict(action='permit' if i < 3 else 'deny', protocol='all',
                             source={'prefix': '::/0' if ':' in prefix else '0.0.0.0/0'},
                             destination={'prefix': prefix})
base['tag_name'] = {'LABLAN': {'rule': rules}}


def dump(*args):
    return subprocess.check_output(['vppctl', 'show', 'acl-plugin', *args], text=True)


try:
    apply({'ip': base})
except ConfigError:
    assert 'LBF-BOOT-DENY' in dump('acl')
    assert 'input acl(s): 1, 0' in dump('interface')
else:
    raise AssertionError('Missing snapshot allowed')
p = Path('/config/native-lab/feed/accepted.json')
p.write_text(json.dumps({'created': int(time.time()), 'deny': '192.0.2.0/24\n2001:db8::/48', 'except': ''}))
apply({'ip': base})
first = dump('interface')
for i in range(2):
    rules['1']['action'] = ['deny', 'permit'][i]
    apply({'ip': base, 'effective': {'ip': base}, 'changed_ip_ifaces': ['eth5']})
    assert dump('interface') == first
    assert dump('acl').count('LBF1-') == 1 and 'LBF-BOOT-DENY' not in dump('acl')
    state = json.loads(subprocess.check_output([feed, 'check']))
    assert state['acl']['count'] == 2 and state['acl']['unchanged']
print('guard, recovered feed and repeated policy edits passed')

# Exercise the page boundary and persistence across a further commit.
deny = '\n'.join(f'240.0.{i // 128}.{i % 128 * 2}' for i in range(10003))
p.with_name('candidate.json').write_text(json.dumps({'created': int(time.time()) + 2, 'deny': deny, 'except': ''}))
subprocess.run([feed, 'refresh'], check=True, stdout=subprocess.DEVNULL)
pages = dump('interface')
apply({'ip': base, 'effective': {'ip': base}, 'changed_ip_ifaces': ['eth5']})
assert pages == dump('interface') and dump('acl').count('LBF1-') == 13
state = json.loads(subprocess.check_output([feed, 'check']))
assert state['acl']['count'] == 10003 and state['before_pages'] == 13
print('13 pages persisted across policy edits')
