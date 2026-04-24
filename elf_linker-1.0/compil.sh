#!/bin/bash

make distclean
autoreconf -vif
autoreconf -vif Examples_fusion
./configure
make 
