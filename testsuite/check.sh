#! /bin/sh
# check script for Toque - A source builder based on recipes.
# Copyright (C) 2012, 2013, 2014 Antonio Diaz Diaz.
#
# This script is free software: you have unlimited permission
# to copy, distribute and modify it.

LC_ALL=C
export LC_ALL
objdir=`pwd`
testdir=`cd "$1" ; pwd`
TOQUE="${objdir}"/toque
framework_failure() { echo "failure in testing framework" ; exit 1 ; }

lzip -V > /dev/null 2>&1
if [ $? != 0 ] ; then echo "lzip is needed to run tests" ; exit 1 ; fi

if [ ! -f "${TOQUE}" ] || [ ! -x "${TOQUE}" ] ; then
	echo "${TOQUE}: cannot execute"
	exit 1
fi

if [ -d tmp ] ; then rm -rf tmp ; fi
mkdir tmp
cd "${objdir}"/tmp
tmpdir=`pwd`

fail=0

printf "testing toque-%s..." "$2"

"${TOQUE}" -h > /dev/null || fail=1
printf .
"${TOQUE}" -V > /dev/null || fail=1
printf .

ln -s "${testdir}"/zutils-1.3-pre1.tar.lz . || framework_failure
echo
"${TOQUE}" build -qN outdir="${tmpdir}"/packages tmpdir="${tmpdir}" nopkg=yes "${testdir}"/zutils.recipe > /dev/null || fail=1
if [ -e packages ] ; then fail=1 ; fi
"${TOQUE}" build -qN outdir="${tmpdir}"/packages tmpdir="${tmpdir}" "${testdir}"/zutils.recipe > /dev/null || fail=1
lzip -tv packages/zutils-1.3-pre1-*+1.tlz || fail=1
"${TOQUE}" build -qN outdir="${tmpdir}"/packages tmpdir="${tmpdir}" arch=noarch "${testdir}"/zutils.recipe > /dev/null || fail=1
lzip -tv packages/zutils-1.3-pre1-noarch+1.tlz || fail=1

if [ ${fail} = 0 ] ; then
	echo "tests completed successfully."
	cd "${objdir}" && rm -r tmp
else
	echo "tests failed."
fi
exit ${fail}
