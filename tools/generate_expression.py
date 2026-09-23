#!/usr/bin/env python3
"""Generate the C++ parser with the pinned ANTLR tool, never at runtime."""
import argparse
import os
from pathlib import Path
import subprocess

p = argparse.ArgumentParser()
p.add_argument('--grammar', required=True)
p.add_argument('--jar', required=True)
p.add_argument('--out', required=True)
p.add_argument('--java', help='Java executable selected by the build system')
a = p.parse_args()
java = a.java or (str(Path(os.environ['JAVA_HOME']) / 'bin/java') if 'JAVA_HOME' in os.environ else 'java')
subprocess.run([java, '-jar', str(Path(a.jar).resolve()), '-Dlanguage=Cpp',
                '-no-listener', '-package', 'templatex_expression_parser',
                '-Xexact-output-dir', '-o', a.out, a.grammar], check=True)
