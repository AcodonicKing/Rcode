from setuptools import setup
from Cython.Build import cythonize

setup(
    name="rcode",
    ext_modules=cythonize("rcode.pyx", language_level="3"),
)