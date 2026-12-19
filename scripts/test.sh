#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh source/build.sh
for suite in port inspector logical install restore reinstall nx-redux; do
  echo "Testing $suite"
  sh "source/$suite-test.sh"
done
