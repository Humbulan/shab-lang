# SHAB Language

SHAB is a programming language project by Humbu Wandeme Trading Enterprise.

## Architecture

SHAB uses a separate compiler frontend and virtual-machine backend.

Source code (`.shab`) will be compiled into SHAB IR (`.ir`), which is
executed by the existing SHAB virtual machine.

## Build

    make

## Usage

    ./shabc --version
    ./shabc --help

The compiler frontend is under development.
