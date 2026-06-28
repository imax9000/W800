#!/usr/bin/env python3

import itertools, pathlib, sys

option_combos = {
  'time': [
    ('forceTimeFormat', [24, 12]),
    ('conf.mainTimeStyle', [1, 2, 3]),
  ],
  'background': [
    ('conf.brandingStyle', [0,1,2,3,4,5]),
  ],
  'battery': [
    ('conf.batteryStyle', [0,1,2]),
  ],
  'info_top': [
    ('conf.infoLeftStyle', [1,2]),
    ('conf.infoRightStyle', [1,2]),
  ],
  'info_bottom': [
    ('conf.bottomStyle', [1,2]),
  ]
}


def generate():
  selected = {}
  if len(sys.argv) > 1:
    for s in sys.argv[1:]:
      selected[s] = True
  for prefix in option_combos:
    if len(selected) > 0 and not selected.get(prefix, False): continue
    knobs = option_combos[prefix]
    options = [range(len(knob[1])) for knob in knobs]
    for conf in itertools.product(*options):
      lines = [
        '#ifdef __cplusplus',
        'ClaySettings& conf = *this;',
        '#endif']
      for i in range(len(conf)):
        lines.append(f'{knobs[i][0]} = {knobs[i][1][conf[i]]};')
      with open(f'configurations/{prefix}_{''.join([str(v) for v in conf])}.inc', 'wt') as f:
        f.write('\n'.join(lines))



def main():
  pathlib.Path('configurations').mkdir(exist_ok=True)
  generate()

if __name__ == '__main__':
  main()
