#! /bin/sh

# $1 is expected to have xsb ececutable + command line options
EMU=$1
FILE=$2
CMD=$3
REFERENCE=${FILE}_old

DIR=`pwd`
BASEDIR=`basename $DIR`

echo "--------------------------------------------------------------------"
echo "Testing $BASEDIR/$FILE"
#echo "$EMU"     # debug check: verify that options have been passed to xsb

# Tests that provide an MT reference compare the actual thread ID in errors.
if [ -f "${FILE}_mt_old" ]; then
    # On Windows XSB ends lines with a carriage return, which must be removed.
    engine_mode=$($EMU --noprompt --nobanner --quietload --nofeedback \
        -e "xsb_configuration(engine_mode,Mode),writeln(Mode),halt." | tr -d '\r')
    case "$engine_mode" in
        multi-threading) REFERENCE=${FILE}_mt_old ;;
        slg-wam) ;;
        *) echo "$BASEDIR/$FILE differ!!! unexpected engine mode: $engine_mode"; exit 1 ;;
    esac
fi

$EMU << EOF
[$FILE].
tell(temp).
$CMD
told.
EOF

# print out differences.
if test -f ${FILE}_new; then
	rm -f ${FILE}_new
fi
    
sort temp > ${FILE}_new
sort "$REFERENCE" > temp

#-----------------------
# print out differences.
#-----------------------
status=0
diff -w ${FILE}_new temp || status=1
if test "$status" = 0 ; then 
	echo "$BASEDIR/$FILE tested"
	rm -f ${FILE}_new
else
	echo "$BASEDIR/$FILE differ!!!"
	diff -w ${FILE}_new temp
fi

rm -f temp
