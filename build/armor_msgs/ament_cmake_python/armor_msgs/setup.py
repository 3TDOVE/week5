from setuptools import find_packages
from setuptools import setup

setup(
    name='armor_msgs',
    version='0.1.0',
    packages=find_packages(
        include=('armor_msgs', 'armor_msgs.*')),
)
