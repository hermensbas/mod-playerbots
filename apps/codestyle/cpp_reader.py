"""Reads just enough C++ to find classes and functions. No compiler is needed."""
import re
from dataclasses import dataclass

COMMENT_OR_TEXT = re.compile(
    r'R"([^()\\ \t\r\n]{0,16})\(.*?\)\1"'
    r'|//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.DOTALL)
TYPE = re.compile(r'\b(class|struct|union|enum)\b(?:\s+(?:class|struct))?\s+(?:\w+\s+)*?(\w[\w:]*)\s*(?:final\s*)?(?::[^:].*)?$', re.DOTALL)
FUNCTION = re.compile(r'((?:[\w~]+(?:<[^<>()]*>)?::)*(?:operator\s*[^\s(]+|~?\w+))\s*\(', re.DOTALL)
CONTROL = re.compile(r'^(?:if|else|for|while|do|switch|try|catch|return|case|default)\b')
MACRO = re.compile(r'^[ \t]*#[ \t]*define\b(?:[^\n]*\\\n)*[^\n]*', re.MULTILINE)
# What can stand before a class or a function without a `;`: public:, an #include, or a macro such as END_TRIGGER().
START = re.compile(r'^\s*(?:(?:public|private|protected)\s*:|#[^\n]*\n|[A-Z][A-Z0-9_]*\([^()\n]*\)[ \t]*\n|\s)*')
TEMPLATE = re.compile(r'^template\s*<.*?>\s*(?=\w)', re.DOTALL)
# The name of a function, with its `(` at the end, and what looks like a function and is none.
LAST_NAME = re.compile(r'((?:\w+(?:<[^<>()]*>)?::)*(?:operator\s*(?:\(\)|[^\s(]+(?:\s*[*&])?)|~?\w+))\s*\($')
OTHER_LINE = re.compile(r'^(?:using|typedef|return|namespace|static_assert|friend\s+class|throw|delete|new)\b|^extern\s*"')
# Rows of a table: names in a context, or the values of a list. They do not make a function hard to read.
DATA_ROW = re.compile(r'^\s*(?:creators\[|\{.*\}?,?\s*$|[\w:]+,\s*$|-?[\d.]+f?,)')


@dataclass
class Scope:
    """A class, a function, or a declaration (a function without its body), with its first line.

    `lines`: how long it is, and data rows do not count. `comment`: '///' or '*/' when there is one for Doxygen above it.
    `owner`: the class around it.
    """
    kind: str
    name: str
    line: int
    lines: int
    comment: str
    owner: str = ''


def blank_comments_and_texts(text):
    """The same text with spaces in place of comments and texts, so that all positions stay the same."""
    return COMMENT_OR_TEXT.sub(blank, text)


def blank(match):
    """Spaces in place of what was found. Line ends stay."""
    return re.sub(r'\S', ' ', match.group())


def kind_of(header, outer):
    """What does a brace after this header open: a namespace, a class, a function, or only a block?"""
    header = START.sub('', header)
    if header.startswith('namespace') or header.startswith('extern'):
        return 'namespace', ''
    if outer not in ('namespace', 'class') or not header or CONTROL.match(header) or header.rstrip().endswith('='):
        return 'block', ''
    plain = TEMPLATE.sub('', header)
    found = TYPE.match(plain) if '(' not in plain.split(':')[0] else None
    if found:
        return ('class' if found[1] in ('class', 'struct') else 'block'), found[2]
    found = FUNCTION.search(plain)
    return ('function', re.sub(r'\s', '', found[1])) if found else ('block', '')


def name_of_declaration(header, owner):
    """The name of the function that this line declares, or nothing for a variable, a macro and so on."""
    plain = TEMPLATE.sub('', START.sub('', header)).strip()
    if not plain or CONTROL.match(plain) or OTHER_LINE.match(plain):
        return ''
    depth = 0
    for place, sign in enumerate(plain):
        before = plain[:place]
        if sign == '<' and not re.search(r'operator\s*<*$', before):
            depth += 1
        elif sign == '>' and depth and before[-1:] != '-':
            depth -= 1
        elif sign == '=' and not depth and not re.search(r'operator\s*[=!<>+\-*/%&|^]*$', before):
            return ''
        elif sign == '(' and not depth:
            found = LAST_NAME.search(plain[:place + 1])
            if not found:
                return ''
            name, kind = re.sub(r'\s', '', found[1]), plain[:found.start()].strip()
            # Without a type in front it is a constructor, or a macro. A text or a number in it: a variable.
            is_macro = not kind and not owner and '::' not in name
            is_variable = not owner and re.match(r'\(\s*(?:[-\d"\'&]|\w+\s*\+)', plain[place:])
            return '' if is_macro or is_variable else name
    return ''


def comment_above(lines, line):
    """The sign of the comment for Doxygen above this line (or above its template or macro): `///`, `*/` or nothing."""
    above = line - 1
    while above >= 0 and re.match(r'\s*(?:template\s*<|\[\[)', lines[above]):
        above -= 1
    found = re.match(r'\s*(///)|.*(\*/)\s*$', lines[above]) if above >= 0 else None
    return found[1] or found[2] if found else ''


def read_scopes(text, code):
    """All classes and functions of a file that are not inside a function or a macro. `code`: without comments."""
    code = re.sub(r'^[ \t]*#[^\n]*', blank, MACRO.sub(blank, code), flags=re.MULTILINE)
    lines, code_lines, stack, start, found = text.split('\n'), code.split('\n'), [], 0, []
    line_of = [0]
    for match in re.finditer('\n', code):
        line_of.append(match.end())

    def line_at(position):
        low, high = 0, len(line_of)
        while high - low > 1:
            middle = (low + high) // 2
            low, high = (middle, high) if line_of[middle] <= position else (low, middle)
        return low

    def class_around():
        return next((name for kind, name, *_ in reversed(stack) if kind == 'class'), '')

    for match in re.finditer(r'[{};]', code):
        sign, position = match.group(), match.start()
        if sign == ';':
            header = code[start:position]
            if not stack or stack[-1][0] in ('namespace', 'class'):
                if name := name_of_declaration(header, class_around()):
                    first = line_at(start + len(header) - len(START.sub('', header)))
                    found.append(Scope('declaration', name, first + 1, 1, comment_above(lines, first), class_around()))
            start = position + 1
            continue
        if sign == '}':
            if stack:
                kind, name, first, opened_as_value = stack.pop()
                if kind in ('class', 'function'):
                    last = line_at(position)
                    size = sum(not DATA_ROW.match(row) or row.strip() in ('{', '}') for row in code_lines[first:last + 1])
                    found.append(Scope(kind, name, first + 1, size, comment_above(lines, first), class_around()))
                if opened_as_value:
                    continue
            start = position + 1
            continue

        header, outer = code[start:position], stack[-1][0] if stack else 'namespace'
        # A default value between the brackets of a function: `std::set<uint32> entries = {}`.
        if outer in ('namespace', 'class') and header.count('(') > header.count(')'):
            stack.append(('value', '', 0, True))
            continue
        # `value{1}` in the list of a constructor, or a default value: no new scope.
        if outer in ('namespace', 'class') and re.search(r'[\w>]$', header) and re.search(r'[):,=]', header) \
                and not re.search(r'\)\s*(?:const|noexcept|override|final|\s)*$', header) \
                and not re.match(r'namespace\b', START.sub('', header)) \
                and not TYPE.match(TEMPLATE.sub('', START.sub('', header))):
            stack.append(('value', '', 0, True))
            continue
        kind, name = kind_of(header, outer)
        first = line_at(start + len(header) - len(START.sub('', header)))
        stack.append((kind, name, first, False))
        start = position + 1
    return found
