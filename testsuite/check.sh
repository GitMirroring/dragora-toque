#! /bin/sh
# check script for Toque - A source builder based on recipes.
# Copyright (C) 2012, 2013, 2014 Antonio Diaz Diaz.
# Copyright (C) 2014 Matias A. Fonzo.
#
# This script is free software: you have unlimited permission
# to copy, distribute and modify it.

LC_ALL=C
export LC_ALL
objdir=`pwd`
testdir=`cd "$1" ; pwd`
TOQUE="${objdir}"/toque
test_integrity() {
	for package in "$1" ; do
                echo "$package"
		if [ ! -f "$package" ] ; then
			return 1
		fi
	done
}

if [ ! -x "${TOQUE}" ] ; then
	echo "${TOQUE}: cannot execute"
	exit 126
fi

[ -d tmp ] && rm -rf tmp;
mkdir tmp
cd "${objdir}"/tmp
tmpdir=`pwd`

fail=0

printf "testing toque-%s..." "$2"

"${TOQUE}" -h > /dev/null || fail=1
printf .
"${TOQUE}" -V > /dev/null || fail=1
printf .

ln -s "${testdir}"/zutils-1.2.tar.lz .
echo
"${TOQUE}" -qNn -o "${tmpdir}"/packages -t "${tmpdir}" "${testdir}"/zutils.recipe > /dev/null || fail=1
[ -d packages ] && fail=1
"${TOQUE}" -qN -o "${tmpdir}"/packages -t "${tmpdir}" "${testdir}"/zutils.recipe > /dev/null || fail=1
test_integrity packages/zutils-1.2-*+1.tlz || fail=1
"${TOQUE}" -qN -o "${tmpdir}"/packages -t "${tmpdir}" arch=noarch "${testdir}"/zutils.recipe > /dev/null || fail=1
test_integrity packages/zutils-1.2-noarch+1.tlz || fail=1

if [ ${fail} = 0 ] ; then
	echo "tests completed successfully."
	cd "${objdir}" && rm -r tmp
else
	echo "tests failed."
fi
exit ${fail}

