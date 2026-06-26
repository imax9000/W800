import os
import types
from waflib.Tools import cxx,c_preproc
from waflib.TaskGen import after_method,feature
from sdk_helpers import get_node_from_abspath

def configure(conf):
  CROSS_COMPILE_PREFIX="arm-none-eabi-"
  conf.env.AS=CROSS_COMPILE_PREFIX+"g++"
  conf.env.AR=CROSS_COMPILE_PREFIX+"ar"
  conf.env.CC=CROSS_COMPILE_PREFIX+"gcc"
  conf.env.CXX=CROSS_COMPILE_PREFIX+"g++"
  conf.env.LD=CROSS_COMPILE_PREFIX+"ld"
  conf.env.SIZE=CROSS_COMPILE_PREFIX+"size"
  optimize_flag="-Os"
  conf.load("gxx")
  pebble_cflags=[
    "-mcpu=cortex-m3",
    "-mthumb",
    "-ffunction-sections",
    "-fdata-sections",
    "-fcommon",
    "-g",
    "-fPIE",
    "-fno-unwind-tables",
    "-fno-exceptions",
    "-fno-rtti",
    "-fno-threadsafe-statics",
    "-flto",
    optimize_flag,]
  c_warnings=[
    "-Wall",
    "-Wextra",
    "-Werror",
    "-Wno-unused-parameter",
    "-Wno-error=unused-function",
    "-Wno-error=unused-variable",
    "-Wno-error=builtin-declaration-mismatch",
    "-Wno-error=format-truncation",
    "-Wno-error=expansion-to-defined",
    "-Wno-error=zero-length-bounds",
    "-Wno-error=cast-function-type",
    "-Wno-error=unused-value",
    "-Wno-error=unused-but-set-variable",
    "-Wno-error=narrowing",
    "-Wno-narrowing",
    "-Wno-error=missing-field-initializers",
  ]
  pebble_cflags.append("-D_TIME_H_")
  pebble_cflags.append("-Dtime_t=long")
  pebble_cflags.extend(c_warnings)
  if os.environ.get("DEBUG", False) or conf.options.debug:
    pebble_cflags.append("-DDEBUG=1")
  else:
    optimize_flag="-O2"
  pebble_linkflags=["-mcpu=cortex-m3","-mthumb","-Wl,--gc-sections","-Wl,--warn-common","-fPIE",optimize_flag,]
  conf.env.prepend_value("CXXFLAGS",pebble_cflags)
  conf.env.prepend_value("LINKFLAGS",pebble_linkflags)
  conf.env.append_value("LDFLAGS", ["-lstdc++"])
  conf.env.SHLIB_MARKER=None
  conf.env.STLIB_MARKER=None

def _wrap_c_preproc_scan(task):
  (nodes,names)=c_preproc.scan(task)
  if"pebble.h"in names:
    nodes.append(get_node_from_abspath(task.generator.bld,task.env.RESOURCE_ID_HEADER))
    nodes.append(get_node_from_abspath(task.generator.bld,task.env.MESSAGE_KEYS_HEADER))
  return nodes,names

@feature("c")
@after_method("process_source")
def fix_pebble_h_dependencies_cxx(task_gen):
  for task in task_gen.tasks:
    if type(task)==cxx.cxx:
      task.scan=types.MethodType(_wrap_c_preproc_scan,task)
