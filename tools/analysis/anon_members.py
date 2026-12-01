"""Name the anonymous struct / union members of a preprocessed C file, for GCC 2.7.

The original compiler silently drops anonymous members. In the preprocessed text (never in the sources) every such member
gets a name and every access to one of its fields gets that name in front: `p->obj` -> `p->_a3.obj`. Line numbers and
the structure layouts do not change. Needs libclang (`pip install --target build/pylib libclang`).
"""
import os
import sys

sys.path.insert(0, os.path.abspath(os.path.join('build', 'pylib')))
from clang import cindex

# only the declarations and member accesses matter; GCC builtins unknown to clang give errors that change neither
ARGS = ['-x', 'cpp-output', '-std=gnu89', '--target=mipsel-linux-gnu', '-ferror-limit=0', '-w']


def anonymous_member(record):
    return record.kind in (cindex.CursorKind.STRUCT_DECL, cindex.CursorKind.UNION_DECL) and bool(cindex.conf.lib.clang_Cursor_isAnonymousRecordDecl(record))


def name_members(path):
    """Rewrite the .i file in place. Returns the errors that clang found about members (empty when all is well)."""
    with open(path, 'rb') as f:
        text = f.read()
    unit = cindex.Index.create().parse(path, ARGS)
    names = {}                                   # offset of an anonymous record -> its member name
    inserts = {}                                 # offset -> text to insert
    accesses = []
    for cursor in unit.cursor.walk_preorder():
        if anonymous_member(cursor):
            offset = cursor.extent.start.offset
            if offset not in names:
                names[offset] = '_a%d' % len(names)
                inserts[text.index(b';', cursor.extent.end.offset)] = ' ' + names[offset]
        elif cursor.kind == cindex.CursorKind.MEMBER_REF_EXPR and cursor.spelling.isidentifier():   # not the implicit steps
            accesses.append(cursor)
    for cursor in accesses:
        field = cursor.referenced
        if field is None:
            continue
        chain = []
        record = field.semantic_parent
        while anonymous_member(record):
            chain.insert(0, names[record.extent.start.offset] + '.')
            record = record.semantic_parent
        if chain:
            offset = cursor.location.offset
            if text[offset:offset + len(cursor.spelling)] != cursor.spelling.encode():
                raise ValueError('%s: member %s is not at offset %d' % (path, cursor.spelling, offset))
            inserts[offset] = ''.join(chain)
    for offset in sorted(inserts, reverse=True):
        text = text[:offset] + inserts[offset].encode() + text[offset:]
    with open(path, 'wb') as f:
        f.write(text)
    return [d.spelling for d in unit.diagnostics if 'no member named' in d.spelling]
