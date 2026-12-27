"""The Linux build of the servers: writes build/linux/build.ninja from the source lists of targets.py.

    python3 Platform/Linux/build.py && ninja -f build/linux/build.ninja

GCC 14 or later is needed (docs/LINUX.md).
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, ROOT)
os.chdir(ROOT)
import targets  # noqa: E402

OUT = 'build/linux'
CXX = os.environ.get('CXX', 'g++-14')
FLAGS = ('-std=gnu++20 -O2 -g -pthread -fshort-wchar -fno-strict-aliasing -fwrapv -fno-enforce-eh-specs '
         '-fnon-call-exceptions -fasynchronous-unwind-tables -fno-delete-null-pointer-checks '
         '-D_GLIBCXX_EXTERN_TEMPLATE=0 -D_GLIBCXX_ASSERTIONS -I%s/stl '
         '-DNDEBUG -DOPENVSRO_NO_UI -finput-charset=latin1 '
         '-fexec-charset=latin1 -IPlatform/Linux/include -IJMX_Library -IJMX_ServerFramework -IJMX_CommonServers '
         '-I. -include toolset_linux.h -Wall -Wno-unknown-pragmas -Wno-reorder -Wno-format -Wno-switch '
         '-Wno-multichar -Wno-sign-compare -Wno-invalid-offsetof -Wno-class-memaccess') % OUT
WRAP = ['__gxx_personality_v0', 'wcslen', 'wmemcpy', 'wmemmove', 'wmemset', 'wmemcmp', 'wmemchr']
LDFLAGS = '-pthread -rdynamic ' + ' '.join('-Wl,--wrap=' + w for w in WRAP)

# Sources with a Linux version of their own, or that have no use there.
REPLACED = {
    'JMX_Library/BSLib/BSDebug.cpp',        # BSDebugLinux.cpp
    'JMX_Library/BSLib/CrashReport.cpp',
}


def posix(sources):
    return [s for s in (f.replace('\\', '/') for f in sources) if s not in REPLACED]


class Ninja:
    def __init__(self):
        self.lines = ['cxx = ' + CXX, 'flags = ' + FLAGS, 'ldflags = ' + LDFLAGS,
                      'rule cc', '  command = $cxx $flags $extra -MMD -MF $out.d -c $in -o $out',
                      '  depfile = $out.d', '  deps = gcc', '  description = CC $in',
                      'rule ar', '  command = rm -f $out && ar rcs $out $in', '  description = AR $out',
                      'rule link', '  command = $cxx $ldflags $in $libs -o $out', '  description = LINK $out',
                      'rule test', '  command = $in > $out 2>&1 || (cat $out; rm -f $out; exit 1)',
                      '  description = TEST $in']

    def cc(self, sources, extra=''):
        objs = []
        for s in sources:
            obj = '%s/obj/%s.o' % (OUT, os.path.splitext(s)[0])
            self.lines += ['build %s: cc %s' % (obj, s)] + (['  extra = ' + extra] if extra else [])
            objs.append(obj)
        return objs

    def build(self, rule, out, inputs, **variables):
        self.lines.append('build %s: %s %s' % (out, rule, ' '.join(inputs)))
        self.lines += ['  %s = %s' % kv for kv in variables.items()]
        return out


def main():
    # First: the first compile needs the headers, and Ninja knows of them from the compiler.
    subprocess.run([sys.executable, 'Platform/Linux/gen_stl.py', CXX, OUT + '/stl'], check=True)
    n = Ninja()
    platform = sorted('Platform/Linux/' + f for f in os.listdir('Platform/Linux') if f.endswith('.cpp'))
    # Asio is a header library; only this source sees it (targets.py).
    asio = '-DASIO_STANDALONE -DASIO_NO_DEPRECATED -isystem ThirdParty/asio-1.40.0/include'
    net = 'JMX_Library/BSNet/NetSocket.cpp'
    libs = [n.build('ar', OUT + '/lib/libbsnet.a',
                    n.cc([s for s in posix(targets.BSNET) if s != net]) + n.cc([net], asio)),
            n.build('ar', OUT + '/lib/libbslib.a', n.cc(posix(targets.BSLIB)))]
    # What has no window; WinMain.cpp is the main program of each server.
    def server(sources):
        return posix(f for f in sources if f not in targets.WINDOW_FILES)

    libs.insert(0, n.build('ar', OUT + '/lib/libserverframework.a',
                           n.cc(sorted(set(server(targets.SRVFW) + server(targets.FW_MODULE))))))
    # The libraries use each other.
    group = '-Wl,--start-group %s -Wl,--end-group -lodbc' % ' '.join(libs)
    # The platform objects go into every program as they are: one installs the fault handlers.
    base = n.cc(platform)
    tests = []
    # The network engine under load: not one of the tests, its output has rates.
    bench = n.build('link', OUT + '/tests/NetBench', n.cc(['tests/NetBench.cpp']) + base + ['|'] + libs, libs=group)
    for name in ('StlChecks', 'ThreadDep', 'LockFree', 'PointerContainers', 'ChunkPool'):
        exe = n.build('link', '%s/tests/%s' % (OUT, name),
                      n.cc(['tests/%s.cpp' % name]) + base + ['|'] + libs, libs=group)
        tests.append(n.build('test', exe + '.txt', [exe]))
    servers = []
    for name, sources in (('DownloadServer', targets.DOWNLOAD), ('FarmManager', targets.FARM)):
        servers.append(n.build('link', '%s/bin/%s' % (OUT, name),
                               n.cc(['JMX_CommonServers/%s/WinMain.cpp' % name] + server(sources)) + base + ['|'] + libs,
                               libs=group))
    n.lines += ['build servers: phony ' + ' '.join(servers), 'build lib: phony ' + ' '.join(libs + base), 'build tests: phony ' + ' '.join(tests),
                'build netbench: phony ' + bench,
                'default lib']
    os.makedirs(OUT, exist_ok=True)
    text = '\n'.join(n.lines) + '\n'
    path = OUT + '/build.ninja'
    if not os.path.exists(path) or open(path).read() != text:
        open(path, 'w').write(text)


main()
