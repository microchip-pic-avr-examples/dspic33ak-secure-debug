from setuptools import setup, find_packages

setup(
    name='secure-debug-utils',
    version='1.0.0',
    author='c19285',
    packages=find_packages() + ['usbcommunication'],
    install_requires=[
        'pyusb',
        'libusb-package',
        'cryptography',
        'lxml',
        'argparse',
        # add any dependencies required by your package
    ],
    entry_points={
        'console_scripts': [
            'pyicdscript  = pyicdscriptutils:main',
        ],
    },
)