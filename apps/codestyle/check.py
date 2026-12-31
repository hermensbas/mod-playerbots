"""Checks the code standard of the module (.agents/docs/cpp-playerbots.md).

`make check` starts it, and .githooks/pre-push before each push. In the folder of the module:

  python apps/codestyle/check.py             checks everything
  python apps/codestyle/check.py --format    repairs the layout and the braces, and checks nothing
  python apps/codestyle/check.py --shorten   takes repaired old code out of old_code.csv

old_code.csv lists the old code that breaks a rule. It may only become shorter: new code has to follow every rule.
"""
import csv
import os
import re
import shutil
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache

sys.dont_write_bytecode = True
from cpp_reader import blank_comments_and_texts, read_scopes  # noqa: E402

CLANG_FORMAT_VERSION = '23.1.1'
MAX_FUNCTION_LINES = 100
OLD_CODE = os.path.join('apps', 'codestyle', 'old_code.csv')
# Dungeons and raids stay almost the same as in the original project, so that its repairs fit.
NOT_OURS = ('src/core/instance/dungeon/', 'src/core/instance/raid/')

POINTER_CAST = re.compile(r'(?<![\w>])\((?:const\s+)?(?:::)?[A-Za-z_][\w:]*(?:<[^<>()]*>)?(?:\s+const)?\s*\*+\s*\)\s*[\w(&*]')
NUMBER_MACRO = re.compile(r'^\s*#\s*define\s+\w+\s+\(?-?\s*(?:0x)?\d')
OLD_NULL = re.compile(r'\bNULL\b')


def own_files():
    """All files of ours, with the paths as git writes them."""
    files = []
    for folder, _, names in os.walk('src'):
        for name in names:
            path = os.path.join(folder, name).replace(os.sep, '/')
            if name.endswith(('.cpp', '.h')) and not path.startswith(NOT_OURS):
                files.append(path)
    return tuple(sorted(files))


def find_clang_format():
    """The program with exactly our version: another one gives another layout."""
    candidates = [shutil.which(name) for name in ('clang-format', 'clang-format-23')]
    # Where pipx puts it. That folder is often not in the PATH before the next login.
    candidates.append(shutil.which('clang-format', path=os.path.expanduser('~/.local/bin')))
    try:
        import clang_format
        candidates.insert(0, clang_format.get_executable('clang-format'))
    except (ImportError, AttributeError):
        pass
    for program in filter(None, candidates):
        answer = subprocess.run([program, '--version'], capture_output=True, text=True).stdout
        if f'version {CLANG_FORMAT_VERSION}' in answer:
            return program
    # Ubuntu does not let pip install into its own Python.
    pip = 'sudo apt install -y pipx && pipx' if sys.platform == 'linux' else f'"{sys.executable}" -m pip'
    sys.exit(f'clang-format {CLANG_FORMAT_VERSION} is missing (another version gives another layout).\n'
             f'Install it: {pip} install clang-format=={CLANG_FORMAT_VERSION}')


def run_clang_format(files, *arguments):
    """Runs it on all files, some at the same time. Returns what it says."""
    program = find_clang_format()
    parts = [files[i:i + 40] for i in range(0, len(files), 40)]
    with ThreadPoolExecutor(8) as pool:
        answers = pool.map(lambda part: subprocess.run([program, *arguments, *part], capture_output=True, text=True), parts)
    return ''.join(answer.stderr for answer in answers)


def format_files(files):
    """Until nothing changes: braces can need a second run."""
    for _ in range(5):
        before = [open(path, 'rb').read() for path in files]
        run_clang_format(files, '-i')
        if before == [open(path, 'rb').read() for path in files]:
            return
    sys.exit('clang-format does not come to an end.')


@lru_cache
def read_files(files):
    """Each file: its code without comments and texts, and its classes and functions."""
    read = {}
    for path in files:
        with open(path, encoding='utf-8') as file:
            text = file.read()
        code = blank_comments_and_texts(text)
        read[path] = code, read_scopes(text, code)
    return read


def find_functions_without_comment(files):
    """Each function has its sentence once: where a header or a class declares it, or else where it is written."""
    own = [(path, scope) for path, (_, scopes) in read_files(files).items() for scope in scopes if scope.kind != 'class']
    # What a header or a class declares: (class, function), and '' for no class.
    declared = {(scope.owner, scope.name.split('::')[-1]) for path, scope in own if scope.owner or path.endswith('.h')}
    faults = []
    for path, scope in own:
        *outer, name = re.sub(r'<[^<>]*>', '', scope.name).split('::')
        is_declared = any((owner, name) in declared for owner in (*outer[-1:], ''))
        is_elsewhere = path.endswith('.cpp') and not scope.owner and (scope.kind == 'declaration' or is_declared)
        if not is_elsewhere and not scope.comment:
            faults.append(f'{path}:{scope.line}: {scope.name}: one sentence above it says what it does, after ///')
        elif is_elsewhere and outer and scope.comment == '///':
            faults.append(f'{path}:{scope.line}: {scope.name} has its sentence in the header. Use // here')
    return sorted(faults)


def find_old_code(files):
    """Counts everything that breaks a rule that clang-format cannot check: (rule, file, name) -> number."""
    found = Counter()
    for path, (code, scopes) in read_files(files).items():
        name = os.path.basename(path)
        found['NULL', name, ''] += len(OLD_NULL.findall(code))
        found['pointer cast', name, ''] += len(POINTER_CAST.findall(code))
        found['#define', name, ''] += sum(bool(NUMBER_MACRO.match(line)) for line in code.split('\n'))
        for scope in scopes:
            if scope.kind == 'class' and not scope.comment:
                found['comment', name, scope.name] += 1
            elif scope.kind == 'function' and scope.lines > MAX_FUNCTION_LINES:
                found['long', name, scope.name] = max(found['long', name, scope.name], scope.lines)
    return Counter({key: number for key, number in found.items() if number})


FAULTS = {
    'NULL': 'use nullptr in place of NULL ({new} here, {old} allowed)',
    'pointer cast': 'use static_cast, dynamic_cast or ToPlayer() in place of a cast like (Player*) ({new} here, {old} allowed)',
    '#define': 'use constexpr or enum for a number, not #define ({new} here, {old} allowed)',
    'comment': 'class {name}: one sentence above it says what it is for, after ///',
    'long': '{name} has {new} lines, {limit} are allowed: split it',
}


def read_old_code():
    if not os.path.isfile(OLD_CODE):
        return {}
    with open(OLD_CODE, encoding='utf-8', newline='') as file:
        return {(row['rule'], row['file'], row['name']): int(row['number']) for row in csv.DictReader(file)}


def write_old_code(old):
    with open(OLD_CODE, 'w', encoding='utf-8', newline='') as file:
        writer = csv.writer(file, lineterminator='\n')
        writer.writerow(('rule', 'file', 'name', 'number'))
        writer.writerows((*key, number) for key, number in sorted(old.items()))


def check_old_code(files):
    """New code follows every rule, and old code does not become worse."""
    old, faults = read_old_code(), []
    for (rule, file, name), number in sorted(find_old_code(files).items()):
        allowed = old.get((rule, file, name), 0)
        if number > allowed:
            faults.append(f'{file}: ' + FAULTS[rule].format(name=name, new=number, old=allowed,
                                                            limit=max(allowed, MAX_FUNCTION_LINES)))
    return faults


def shorten_old_code(files):
    old, now = read_old_code(), find_old_code(files)
    write_old_code({key: min(number, now[key]) for key, number in old.items() if now[key]})


def main():
    files = own_files()
    if '--format' in sys.argv:
        format_files(files)
        return
    if '--shorten' in sys.argv:
        shorten_old_code(files)
        return

    layout = sorted(set(re.findall(r'^(.*?\.(?:cpp|h)):\d+:\d+: error', run_clang_format(files, '--dry-run', '-Werror'), re.M)))
    faults = [f'{path}: the layout is not right, repair it with --format' for path in layout]
    faults += check_old_code(files) + find_functions_without_comment(files)
    print('\n'.join(faults), flush=True)
    linter = subprocess.run([sys.executable, os.path.join('apps', 'codestyle', 'codestyle-cpp.py')])
    if faults or linter.returncode:
        sys.exit(f'\nThe code standard: {len(faults)} faults, and see the list above. The rules: .agents/docs/cpp-playerbots.md')
    print('The code standard: no faults.')


if __name__ == '__main__':
    main()
