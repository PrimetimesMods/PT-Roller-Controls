"""Rebuild the Windows plugin and compare it with the published package."""
import argparse, hashlib, subprocess, sys, zipfile
from pathlib import Path

root = Path(__file__).resolve().parent
src = root / 'src'
out = root / 'build'
out.mkdir(exist_ok=True)
name = 'pt_roller'
package = root / 'downloads' / 'PT_Roller_Controls_1.2.zip'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('zig', type=Path, help='Zig 0.14.1 executable')
parser.add_argument('sdk', type=Path, help='SDK directory containing modloader.h')
parser.add_argument('--test', action='store_true')
args = parser.parse_args()
zig = args.zig.resolve()
lib = zig.parent / 'lib'
if subprocess.check_output([zig,'version'], text=True).strip() != '0.14.1':
    sys.exit('Expected Zig 0.14.1')
if hashlib.sha256((args.sdk/'modloader.h').read_bytes()).hexdigest() != '1c7fc0f47a71bf0321b025d5f9fb16f52d8baef87dfe9e02aaaba7dc1395f6e8':
    sys.exit('Expected the unmodified Mod Loader 4.1.7 SDK header')

def run(*argv):
    subprocess.run([zig,*argv],cwd=out,check=True)

flags = ('-cc1 -triple x86_64-unknown-windows-gnu -emit-obj -mrelocation-model pic '
         '-mms-bitfields -fexceptions -target-cpu x86-64 -nostdsysteminc -nobuiltininc').split()
flags += ['-isystem',lib/'include','-isystem',lib/'libc/include/any-windows-any',
          '-D','__MSVCRT_VERSION__=0xE00','-D','_WIN32_WINNT=0x0a00','-I',args.sdk.resolve()]
flags += ('-O2 -Wno-pragma-pack -Wall -Wextra -Werror -std=c11 -fgnuc-version=4.2.1 '
          '-fms-extensions -exception-model=seh').split()

# Keep import ordering and the original link timestamp for binary comparison.
kernel = ('GetModuleFileNameW GetModuleHandleW GetProcAddress AcquireSRWLockExclusive '
          'ReleaseSRWLockExclusive AcquireSRWLockShared ReleaseSRWLockShared')
libraries = {
    'api-ms-win-crt-string-l1-1-0': 'memset strcmp strlen strncmp strstr memcmp',
    'api-ms-win-crt-math-l1-1-0': 'ceil floor',
    'KERNEL32': kernel + ' __C_specific_handler',
    'api-ms-win-crt-private-l1-1-0': 'memchr memcpy',
    'api-ms-win-crt-stdio-l1-1-0': '__stdio_common_vsprintf',
}
imports = []
for dll, symbols in libraries.items():
    definition = out/(dll+'.def')
    definition.write_text('LIBRARY '+dll+'.dll\nEXPORTS\n'+'\n'.join(symbols.split())+'\n',encoding='ascii')
    imports.append(out/(dll+'.lib'))
    run('dlltool','-m','i386:x86-64','-d',definition,'-l',imports[-1])

def build(source, target, entry):
    run(*flags,'-o',target+'.obj','-x','c',src/source)
    run('lld-link','/dll',entry,'/timestamp:1798349761','/out:'+target+'.dll',target+'.obj',*imports)

build('roller.c',name,'/entry:DllMain')
data = (out/(name+'.dll')).read_bytes()
print('DLL SHA-256',hashlib.sha256(data).hexdigest())
with zipfile.ZipFile(package) as archive:
    for member in archive.namelist():
        file = Path(member).name
        local = data if file == name+'.dll' else (src/file).read_bytes()
        if local != archive.read(member):
            sys.exit('Mismatch: '+file)
print('All package files match byte for byte.')
if args.test:
    import ctypes
    build('test_companion.c','checks','/noentry')
    result = ctypes.CDLL(str(out/'checks.dll')).test()
    if result >= 0:
        sys.exit(f'Failed check at line {result}')
    print(-result,'mock checks passed')
