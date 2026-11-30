"""The shared compiler and native SDK assembler used by every source build."""

from __future__ import annotations

import hashlib
import os
from pathlib import Path
import posixpath
import re
import shutil
import struct
import subprocess

from .dmpsx import (dmpsx_command, merge as merge_dmpsx, stage as stage_dmpsx,
                    verify as verify_dmpsx, view as dmpsx_view)

C_COMPILERS = {
    # Decompals rebuild of the SN Systems GCC 2.7.2 ("cygnus-2.7.2-970404
    # SN32") PSX compiler: the Shadow Tower default.
    "gcc272cdk-native": ("cpppsx-272cdk", "cc1psx-272cdk"),
    "gcc257-native": ("cpppsx-257", "cc1psx-257"),
    "gcc260-native": ("cpppsx-260", "cc1psx-260"),
    # The kit's extensionless CC1PSX (GCC 2.4.1) runs under DOSBox. Its
    # preprocessing and the source-size probe use the native 2.5.7 pair: both
    # are optimizer-independent and see the same headers and MIPS ABI.
    "gcc241-kit": ("cpppsx-257", "cc1psx-257"),
}
DOS_C_COMPILERS = frozenset({"gcc241-kit"})


def run_command(arguments, *, environment=None):
    result = subprocess.run(arguments, capture_output=True, env=environment, check=False)
    if result.returncode:
        detail = (result.stderr or result.stdout).decode(errors="replace")
        raise RuntimeError(f"command failed ({result.returncode}): {detail}")
    return result.stdout


# Real-mode hardware interrupts push their frames onto the running program's
# stack, so stack bytes a DOS tool never initializes depend on where the timer
# IRQ landed. CPE2X copies such bytes into the reserved EXE header words
# (offsets 8..9 change with the emulated CPU rate). `cycles=max` retunes the
# rate from host load, which made those bytes vary between builds; a fixed
# rate ties the IRQ schedule to the executed instruction count instead.
DOS_CYCLES = 'fixed 100000'


def dos_run(root: Path, commands: list[str], phase: str, settings: tuple[str, ...] = ()) -> None:
    batch = phase.upper() + '.BAT'
    (root / batch).write_bytes(('\r\n'.join(commands) + '\r\n').encode('ascii'))
    environment = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy',
                       XDG_CONFIG_HOME=str(root / 'dosbox-config'))
    configuration = [argument for setting in settings for argument in ('-set', setting)]
    result = subprocess.run(['dosbox-x', '-silent', '-fastlaunch', '-set', 'sdl output=surface',
                             '-set', f'cpu cycles={DOS_CYCLES}', *configuration,
                             '-c', f'mount c "{root}"', '-c', 'c:', '-c', batch, '-exit'],
                            cwd=root, env=environment, capture_output=True, timeout=600)
    (root / (phase + '-dosbox.log')).write_bytes(result.stdout + result.stderr)
    if result.returncode:
        raise RuntimeError(f'DOSBox failed during {phase}: {result.returncode}')


def tool_succeeded(root: Path, log: str, product: str, magic: bytes) -> None:
    transcript = (root / log).read_text(errors='replace')
    if not re.search(r'(?m)^0 error\(s\)', transcript):
        errors = [line.strip() for line in transcript.splitlines() if 'Error' in line]
        detail = errors[0] if errors else next(iter(transcript.strip().splitlines()), 'no diagnostic output')
        raise RuntimeError(f'{log}: {len(errors)} native tool errors; first: {detail}')
    path = root / product
    if not path.is_file() or not path.read_bytes().startswith(magic):
        raise RuntimeError(f'{log}: native tool produced no valid {product}')


# ASPSX 2.79D is the DOS build of SDevTC ASPSX 2.79 (the 4.5 kit's
# BIN/DOS/ASPSXD.EXE). Like PSYLINK 2.73D and CPE2X 1.5 it is a plain DOS
# program whose FlashTek X-32VM extender is bound into the executable, so
# DOSBox-X runs it directly and no extender files are staged.
ASPSX_VERSION = '2.79'


def aspsx_command(stem: str, small_data: int) -> str:
    return f'ASPSX.EXE -g -G{small_data} -o {stem}.OBJ {stem}.S > {stem}.TXT'


def rewrite_gte(root: Path, stems: tuple[str, ...]) -> dict[str, int]:
    """Run DMPSX 3.0 on each assembled object; return the GTE words rewritten.

    Psy-Q builds ran DMPSX on the object after `ccpsx -c`. It rewrites
    INLINE_C.H's placeholder words and must leave an object without them
    byte-identical; dmpsx.py explains the view it is given and the checks.
    """
    if not stems:
        return {}
    stage_dmpsx(Path(os.environ['PSYQ_DMPSX']), root)
    objects = {stem: (root / (stem + '.OBJ')).read_bytes() for stem in stems}
    for stem, data in objects.items():
        (root / (stem + '.GTE')).write_bytes(dmpsx_view(data))
        (root / (stem + '.GTO')).unlink(missing_ok=True)
    dos_run(root, [dmpsx_command(stem) for stem in stems], 'gte')
    rewritten = {}
    for stem, data in objects.items():
        output = root / (stem + '.GTO')
        if not output.is_file():
            raise RuntimeError(f'{stem}.OBJ: DMPSX wrote no {output.name}')
        result = merge_dmpsx(data, output.read_bytes(), stem + '.OBJ')
        rewritten[stem] = verify_dmpsx(data, result, stem + '.OBJ')
        (root / (stem + '.OBJ')).write_bytes(result)
        for suffix in ('.GTE', '.GTO'):
            (root / (stem + suffix)).unlink()
    return rewritten


# The `separate` mode models a program whose game constant pools (string
# literals, aggregate initializers, const data) all precede the game switch
# tables, with the SDK libraries' read-only data after the tables (STR.EXE and
# TITLE.EXE show their unit's table directly before LIBSND's `.rdata`). The
# compiler writes both groups to `.rdata`, so the constants move to their own
# `.rodata` section, which the link script places before `.rdata`; the tables,
# like the SDK's read-only data, stay in `.rdata`. Which mechanism separated
# them in the original build is unknown; this models the observed layout.
# ST.EXE and VS.EXE do not have that layout: retail follows each object's
# constants with that object's own tables, object by object, so they use the
# `together` mode below (docs/executable-linking.md).
CONSTANT_SECTION = '.rodata'
JUMP_TABLE_LABEL = re.compile(r'\$L\d+:')
JUMP_TABLE_ROW = re.compile(r'\.(?:gp)?word\s+\$L\d+')


def separate_read_only(assembly: str) -> str:
    """Move every non-switch-table `.rdata` block of cc1 output to `.rodata`.

    GCC emits a switch table as `.rdata`, `.align 3`, a `$Ln:` label and one
    `.word $Lm` row per case; any other `.rdata` block is a constant.
    """
    lines = assembly.split('\n')
    moved = False
    for index, line in enumerate(lines):
        if line.strip() != '.rdata':
            continue
        following = [item.strip() for item in lines[index + 1:index + 4]]
        if (len(following) == 3 and following[0] in ('.align\t3', '.align 3')
                and JUMP_TABLE_LABEL.fullmatch(following[1])
                and JUMP_TABLE_ROW.fullmatch(following[2])):
            continue
        lines[index] = line.replace('.rdata', f'.section\t{CONSTANT_SECTION}')
        moved = True
    if moved:
        # A unit's constant pool ends on an eight-byte boundary: STR.EXE's
        # switch table follows its 0x10c-byte pool after four zero bytes.
        # This is not a rule of every program: ST.EXE (`together` mode, no
        # padding) has pool boundaries that are only four-aligned, such as
        # 0x80011c7c, 0x80011cb4 and 0x8001274c: inside an object cc1's
        # constants follow one another unpadded, and PSYLINK aligns an
        # object's read-only data to four only. The trailing directive makes
        # ASPSX pad the section; nothing follows it.
        lines[-1:] = [lines[-1], f'\t.section\t{CONSTANT_SECTION}', '\t.align\t3', '']
    return '\n'.join(lines)


def keep_read_only_together(assembly: str) -> str:
    """Name every `.rdata` block of cc1 output `.rodata`, keeping cc1's order.

    A headerless FDAT overlay is one program of its own whose read-only data
    is laid out exactly as the compiler emitted it: each function's aggregate
    initializers, then its switch tables after their `.align 3`, then the
    next function's constants (FDAT_242.BIN interleaves two constant runs
    around a table), with no padding after the last constant (FDAT_442.BIN's
    code follows its 0x1cc-byte handler tables directly). The blocks keep
    their order and alignment directives; only the section name changes, so
    the unit's RODATA() claim covers its whole read-only run.
    """
    return '\n'.join(line.replace('.rdata', f'.section\t{CONSTANT_SECTION}')
                     if line.strip() == '.rdata' else line
                     for line in assembly.split('\n'))


# How a unit's read-only data is sectioned: `separate` (constants to .rodata,
# switch tables in .rdata, the pool padded to eight bytes) for the PS-X EXE
# programs; `together` (cc1 order, unpadded) for the FDAT overlays and any
# program whose config/images.toml row selects it (scripts/kf/retail.py).
READ_ONLY_MODES = {'separate': separate_read_only, 'together': keep_read_only_together}


def dos_text(path: Path) -> None:
    # The DOS reader needs CRLF. No directives, instructions or literals change.
    path.write_bytes(path.read_bytes().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))


# A cpp line marker and its file name: `# 12 "src/units/st/../../game/x.c" 2`.
LINE_MARKER_RE = re.compile(rb'^(#[ \t]*(?:line[ \t]+)?[0-9]+[ \t]+")((?:[^"\\\n]|\\.)*)(")', re.M)


def normalize_line_markers(preprocessed: bytes) -> bytes:
    """Spell the file name of every cpp line marker without `.`/`..` steps.

    cc1 copies these names into the assembly's `.file` directives, which are
    debug information only: ASPSX writes them to the object's debug records,
    and PSYLINK sends those to the .SYM file, never into a linked image. A
    fragment a unit wrapper reaches through `#include "../../game/x.c"` would
    otherwise be named `src/units/st/../../game/x.c`; the normalized
    `src/game/x.c` keeps the names short (see ASPSX_FILE_NAME_LIMIT). Every
    other byte of the preprocessed text stays as cpp wrote it.
    """
    def normal(match: re.Match[bytes]) -> bytes:
        name = match.group(2)
        if not name:
            return match.group(0)
        spelled = posixpath.normpath(name.decode('latin-1')).encode('latin-1')
        return match.group(1) + spelled + match.group(3)

    return LINE_MARKER_RE.sub(normal, preprocessed)


# ASPSX 2.79D copies every `.file` name into the object as `C:\NAME`
# (upper case, backslashes) behind a one-byte length. A name longer than 252
# characters wraps that length and leaves a malformed object (lnk.read rejects
# it). Probed 2026-11-30 with 20..1000-character names: 2.79D never hangs (the
# KF2 note was about ASPSX 1.07), and up to 252 characters the object's code,
# data and relocations are identical to a short-name control. cc1psx-272cdk
# writes the full marker name for the main source and before each function
# (the file that holds it: a unit source or a fragment, e.g.
# `src/game/player/player_status.c`) and a basename at every other file
# switch, so code files are bounded in full and headers by their basename.
ASPSX_FILE_NAME_LIMIT = 252
# The name the manifest path lint reads (normalized checkout-relative paths).
ASPSX_MAX_FILE_NAME = ASPSX_FILE_NAME_LIMIT


def check_file_names(preprocessed: bytes) -> None:
    """Refuse cpp output naming a file ASPSX cannot record (ASPSX_FILE_NAME_LIMIT)."""
    for match in LINE_MARKER_RE.finditer(preprocessed):
        name = match.group(2).decode('latin-1')
        header = name.lower().endswith('.h')
        recorded = posixpath.basename(name) if header else name
        if len(recorded) > ASPSX_FILE_NAME_LIMIT:
            raise ValueError(f'{recorded}: {len(recorded)} characters; ASPSX {ASPSX_VERSION} '
                             f'records at most {ASPSX_FILE_NAME_LIMIT} per file name (shorten '
                             'the path or build from a shallower directory)')


def preprocessor_command(source: Path, *, compiler: str, include_dirs: tuple[Path, ...],
                         defines: tuple[str, ...] = (), cwd: Path | None = None) -> list[str]:
    """The cpp invocation for one C source (`kf layout` preprocesses the same way)."""
    cpp = C_COMPILERS[compiler][0]
    includes = [argument for path in include_dirs for argument in ('-I', str(Path(path).resolve()))]
    # The name becomes the assembly's `.file`; long names are a hazard for
    # ASPSX, so a checkout-relative spelling keeps deep worktrees buildable.
    return [cpp, '-lang-c', '-undef', '-nostdinc', *includes,
            *(f'-D{value}' for value in defines),
            os.path.relpath(Path(source).resolve(), cwd if cwd is not None else Path.cwd())]


def compile_c(source: Path, root: Path, stem: str, *, compiler: str,
              optimization: str, small_data: int, include_dirs: tuple[Path, ...],
              cc1_flags: tuple[str, ...] = (), defines: tuple[str, ...] = (),
              cc1_override: Path | None = None,
              environment: dict[str, str] | None = None, run=run_command,
              read_only: str = 'separate') -> dict:
    cc1 = C_COMPILERS[compiler][1]
    section_read_only = READ_ONLY_MODES[read_only]
    preprocessed, assembly = root / (stem + '.I'), root / (stem + '.S')
    cpp_command = preprocessor_command(source, compiler=compiler, include_dirs=include_dirs,
                                       defines=defines)
    text = normalize_line_markers(run(cpp_command))
    check_file_names(text)
    preprocessed.write_bytes(text)
    cc1_command = [str(cc1_override) if cc1_override else cc1, '-quiet', '-g', f'-{optimization}',
                   f'-G{small_data}', *cc1_flags, str(preprocessed), '-o', str(assembly)]
    probe = {}
    if compiler in DOS_C_COMPILERS:
        if cc1_override is not None:
            raise ValueError(f'{compiler} has no cc1 override')
        stage_kit_gcc241(root / 'CC1.EXE')
        assembly.unlink(missing_ok=True)
        dos_command = ['CC1', '-quiet', '-g', f'-{optimization}', f'-G{small_data}', *cc1_flags,
                       preprocessed.name, '-o', assembly.name]
        dos_run(root, [' '.join([*dos_command, '>', stem + '.CC1'])], 'cc1')
        if not assembly.is_file() or not assembly.stat().st_size:
            log = root / (stem + '.CC1')
            detail = log.read_text(errors='replace').strip() if log.is_file() else ''
            raise RuntimeError(f'kit CC1PSX produced no assembly: {detail or "no output"}')
        probe = {'size_probe_command': cc1_command}
        cc1_command = dos_command
    else:
        run(cc1_command, environment=environment)
    text = assembly.read_bytes().decode('latin-1')
    assembly.write_bytes(section_read_only(text).encode('latin-1'))
    dos_text(assembly)
    return {'object': stem + '.OBJ', 'assembly': stem + '.S', 'log': stem + '.TXT',
            'preprocessor_command': cpp_command, 'compiler_command': cc1_command, **probe,
            'assembler_command': aspsx_command(stem, small_data),
            'dmpsx_command': dmpsx_command(stem),
            'assembly_sha256': hashlib.sha256(assembly.read_bytes()).hexdigest()}


def stage_kit_gcc241(target: Path) -> None:
    """Write the kit's GCC 2.4.1 cc1 as a stubbed DOS executable.

    The Psy-Q 3.0 kit ships CC1PSX 2.4.1 as a bare go32 COFF image beside
    the go32-stubbed 2.6.0 CC1PSX.EXE. Prefixing that stub to the 2.4.1 image
    makes it runnable under DOSBox; neither compiler image is modified.
    """
    compiler = Path(os.environ['PSYQ_SDK']) / 'COMPILER'
    stubbed = (compiler / 'CC1PSX.EXE').read_bytes()
    image = (compiler / 'CC1PSX').read_bytes()
    last_page_bytes, pages = struct.unpack_from('<HH', stubbed, 2)
    stub_size = pages * 512 - ((512 - last_page_bytes) if last_page_bytes else 0)
    i386_coff = b'\x4c\x01'
    if (stubbed[:2] != b'MZ' or stubbed[stub_size:stub_size + 2] != i386_coff
            or image[:2] != i386_coff):
        raise RuntimeError('unexpected kit CC1PSX layout; cannot stage GCC 2.4.1')
    target.write_bytes(stubbed[:stub_size] + image)


def compile_classic(source: Path, root: Path, stem: str, *, include_dirs: tuple[Path, ...],
                    defines: tuple[str, ...] = (), **options) -> dict:
    """Use GCC's original MIPS headers and the driver definitions they require."""
    if options.get('compiler') != 'gcc257-native':
        raise ValueError('classic requires GCC 2.5.7 and its original headers')
    headers = Path(os.environ['PSYQ_C_INCLUDE'])
    provenance = {name: hashlib.sha256((headers / name).read_bytes()).hexdigest()
                  for name in ('stdarg.h', 'va-mips.h')}
    # gcc.c supplies the version; config/mips/psx.h selects little-endian MIPS.
    driver_defines = ('__GNUC__=2', '__GNUC_MINOR__=5', '__mips__', '__MIPSEL__')
    result = compile_c(source, root, stem, include_dirs=(headers, *include_dirs),
                       defines=(*driver_defines, *defines), **options)
    return {**result, 'compiler_headers': provenance}


def assemble(root: Path, stem: str, small_data: int) -> bytes:
    return assemble_many(root, (stem,), small_data)[stem]


def assemble_many(root: Path, stems: tuple[str, ...], small_data: int) -> dict[str, bytes]:
    shutil.copyfile(os.environ['PSYQ_ASPSX'], root / 'ASPSX.EXE')
    for stem in stems:
        dos_text(root / (stem + '.S'))
        (root / (stem + '.OBJ')).unlink(missing_ok=True)
    dos_run(root, [aspsx_command(stem, small_data) for stem in stems], 'asm')
    for stem in stems:
        tool_succeeded(root, stem + '.TXT', stem + '.OBJ', b'LNK\x02')
    rewrite_gte(root, stems)
    return {stem: (root / (stem + '.OBJ')).read_bytes() for stem in stems}
