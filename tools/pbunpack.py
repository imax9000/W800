import argparse, struct

def main():
  parser = argparse.ArgumentParser(description='extract data files from .pbpack')

  parser.add_argument('pbpack_path', help='path to pbpack')
  parser.add_argument(
      '--system',
      default=False,
      action='store_true',
      help='Indicate this pbpack is a system pbpack',
  )

  args = parser.parse_args()

  with open(args.pbpack_path, 'rb') as f:
    extract(f, args.system)

class Entry:
  def __init__(self, index, offset, length, csum):
    self.index = index
    self.offset = offset
    self.length = length
    self.csum = csum

  @classmethod
  def deserialize(cls, data):
    (index, offset, length, csum) = struct.unpack('<IIII', data)
    return cls(index, offset, length, csum)

  def __str__(self):
    return f'[{self.index}] = offset:{self.offset} length:{self.length} csum:{self.csum}'

def extract(file, is_system=False):
  table_size = 768 if is_system else 256
  content_start = 3*4 + table_size * 4*4

  (num_files, csum, timestamp) = struct.unpack('<III', file.read(4*3))

  entries = []
  for i in range(num_files):
    entries.append(Entry.deserialize(file.read(4*4)))

  for entry in entries:
    file.seek(content_start + entry.offset)
    content = file.read(entry.length)
    with open(f'{entry.index}.dat', 'wb') as out:
      out.write(content)



if __name__ == '__main__':
  main()
