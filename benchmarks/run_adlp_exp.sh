#!/bin/bash

function usage() {
/bin/cat 2>&1 <<"EOF"
     
Usage: ./run_adlp_exp.sh prog [ prog args ]

   run adlp experiments with different P and S values 
   assumes source is prog.cpp and is available in current directory
   assumes makefile to build prog is available in current directory 

Options: 
   --help    print this help message

Optionss with values:


Examples:

   ./run_adlp_exp.sh blackscholes_adlp 1000  

EOF
	exit 1
}

if [ "$1" = "--help" ]; then
	usage
fi

prog=$1
shift
args=$@
src=${prog}.cpp

[ -r $src ] || { echo "couldn't file source file $src"; exit 0; }

function get_perf() {
	pack=$1
	stride=$2
	time=`./${prog} ${args} | grep "compute" | awk '{print $3}'`

	# LLC miss rate 
	LLC=`perf stat -e LLC-loads,LLC-load-misses ./$prog ${args} 2>&1 | grep hits | awk '{print $4}'` 
	LLC=`echo $LLC | sed 's/\%//'`

	# L1 miss rate 
	L1=`perf stat -e L1-dcache-loads,L1-dcache-load-misses ./$prog $i 2>&1 | grep hits | awk '{print $4}'`
	L1=`echo $L1 | sed 's/\%//'`

	echo $pack,$stride,$time,$LLC,$L1
}

function eval_default_case() {
	pack=1
	stride=1
	cp $src $src.orig
	sed "s/__STRIDE/${stride}/g" $src > tmp1
	sed "s/__PACK/${pack}/g" tmp1 > tmp2
	
	cp tmp2 $src
	make &> /dev/null
	cp $src.orig $src

	get_perf ${pack} ${stride}

}

function eval_end_case() {
	dim=$1

	pack=-1
	stride=1

	cp $src $src.orig
	sed "s/__STRIDE/${stride}/g" $src > tmp1
	sed "s/__PACK/${pack}/g" tmp1 > tmp2
	
	cp tmp2 $src
	make &> /dev/null
	cp $src.orig $src

	get_perf ${pack} ${stride}
	
}

function one_dim_search() {
	lb=$1
	ub=$2
	step=$3
	dim=$4

	stride_def_val=1
	pack_def_val=1

	param_val=${lb}
	while [ ${param_val} -le $ub ]; do 
		cp $src $src.orig
		if [ ${dim} == "stride" ]; then 
				sed "s/__STRIDE/${param_val}/g" $src > tmp1
				sed "s/__PACK/${pack_def_val}/g" tmp1 > tmp2
		fi
		if [ ${dim} == "pack" ]; then 
				sed "s/__STRIDE/${stride_def_val}/g" $src > tmp1
				sed "s/__PACK/${param_val}/g" tmp1 > tmp2
		fi
		cp tmp2 $src
		make &> /dev/null
		cp $src.orig $src
		
		if [ ${dim} == "stride" ]; then
				get_perf ${pack_def_val} ${param_val}
		fi
		if [ ${dim} == "pack" ]; then
				get_perf ${param_val} ${stride_def_val}
		fi		
		param_val=$((${param_val} + $step))
	done
	# cleanup 
	rm -rf tmp1 tmp2
}

function multi_dim_search() {
	lb_pack=$1
	ub_pack=$2
	step_pack=$3

	lb_stride=$4
	ub_stride=$5
	step_stride=$6


	pack=${lb_pack}
	while [ ${pack} -le ${ub_pack} ]; do 
		stride=${lb_stride}
		while [ ${stride} -le ${ub_stride} ]; do 
			cp $src $src.orig
			sed "s/__STRIDE/${stride}/g" $src > tmp1
			sed "s/__PACK/${pack}/g" tmp1 > tmp2
			
			cp tmp2 $src
			make &> /dev/null
			cp $src.orig $src
			
			get_perf ${pack} ${stride}
			stride=$((${stride} + $step_stride))
		done
		pack=$((${pack} + $step_pack))
	done
	# cleanup 
	rm -rf tmp1 tmp2
}

eval_default_case 
#one_dim_search 2 32 1 pack
#multi_dim_search 16 32 16 2 10 1 
eval_end_case 

