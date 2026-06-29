#
# This file is the default set of rules to compile a Pebble project.
#
# Feel free to customize this to your needs.
#

import json
import os, os.path
try:
    from sh import CommandNotFound, jshint, cat, ErrorReturnCode_2
    hint = jshint
except (ImportError, CommandNotFound):
    hint = None

top = '.'
out = 'build'


def options(ctx):
    ctx.load('pebble_sdk')
    ctx.load('pebble_sdk_gxx', tooldir='./waftools')
    ctx.add_option('--fake-timestamp', dest='fake_timestamp', help='Specify a fixed timestamp to display instead of actual time')


def configure(ctx):
    ctx.load('pebble_sdk')
    ctx.load('pebble_sdk_gxx', tooldir='./waftools')
    with open('resources.json', 'rt') as f: resources = json.loads(f.read())
    for name in ctx.all_envs:
        env = ctx.all_envs[name]
        if ctx.options.fake_timestamp:
            env.append_value('DEFINES', f'FIXED_TIME={ctx.options.fake_timestamp}')
        if 'PLATFORM' not in env: continue
        for tag in env.PLATFORM['TAGS']:
            if tag in resources:
                print(f'{name} | adding resources for tag {tag}')
                env.append_value('RESOURCES_JSON', resources[tag])


def build(ctx):
    if False and hint is not None:
        try:
            hint([node.abspath() for node in ctx.path.ant_glob("src/**/*.js")], _tty_out=False) # no tty because there are none in the cloudpebble sandbox.
        except ErrorReturnCode_2 as e:
            ctx.fatal("\nJavaScript linting failed (you can disable this in Project Settings):\n" + e.stdout)

    ctx.load('pebble_sdk')
    ctx.load('pebble_sdk_gxx', tooldir='./waftools')

    build_worker = os.path.exists('worker_src')
    binaries = []

    platforms = ctx.env.TARGET_PLATFORMS
    if os.environ.get("PEBBLE_EMULATOR", False):
        platforms = [os.environ["PEBBLE_EMULATOR"]]

    for p in platforms:
        ctx.set_env(ctx.all_envs[p])
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_program(source=ctx.path.ant_glob('src/c/**/*.cpp'), target=app_elf)
        settings_override = ctx.path.find_node('src/c/settings.debug.inc')
        if settings_override:
            ctx.add_manual_dependency(
                ctx.path.find_node('src/c/settings.cpp'), settings_override)

        if build_worker:
            worker_elf = '{}/pebble-worker.elf'.format(ctx.env.BUILD_DIR)
            binaries.append({'platform': p, 'app_elf': app_elf, 'worker_elf': worker_elf})
            ctx.pbl_worker(source=ctx.path.ant_glob('worker_src/c/**/*.c'), target=worker_elf)
        else:
            binaries.append({'platform': p, 'app_elf': app_elf})

    ctx.set_group('bundle')
    ctx.pbl_bundle(binaries=binaries, js=ctx.path.ant_glob(['src/pkjs/**/*.js', 'src/pkjs/**/*.json']), js_entry_file='src/pkjs/index.js')
