project(libc-pthreads)

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -nostdinc -std=gnu11 -Wno-error=int-conversion")

include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/resolver)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../private)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/..)

add_definitions(
	-DPRIVATE
	-D__LIBC__
	-D__DARWIN_UNIX03=1
	-D__DARWIN_64_BIT_INO_T=1
	-D__DARWIN_NON_CANCELABLE=1
	-D__DARWIN_VERS_1050=1
	-D_FORTIFY_SOURCE=0
	-D__PTHREAD_BUILDING_PTHREAD__=1
	-D__PTHREAD_EXPOSE_INTERNALS__
	-D__POSIX_LIB__

	#-DDARLING_BUILDING_OLD_PTHREAD=1
)

set(pthread_common_sources
	pthread_atfork.c
	pthread.c
	pthread_cond.c
	pthread_cwd.c
	pthread_dependency.c
	pthread_mutex.c
	#old-pthread/pthread_mutex.c
	pthread_rwlock.c
	pthread_tsd.c
	pthread_cancelable.c
	qos.c
	resolver/resolver.c
	pthread_asm.S
)
set(pthread_sources
	${pthread_common_sources}
	pthread_workgroup.c
	variants/pthread_cancelable_cancel.c
)

SET_SOURCE_FILES_PROPERTIES(pthread_mutex.c PROPERTIES COMPILE_FLAGS "${CMAKE_C_FLAGS}")
SET_SOURCE_FILES_PROPERTIES(pthread.c PROPERTIES COMPILE_FLAGS "${CMAKE_C_FLAGS} -DLIBC_ALIAS_PTHREAD_CANCEL -DLIBC_ALIAS_PTHREAD_SETCANCELSTATE -DLIBC_ALIAS_PTHREAD_SETCANCELTYPE -DLIBC_ALIAS_PTHREAD_SIGMASK -DLIBC_ALIAS_PTHREAD_TESTCANCEL")
SET_SOURCE_FILES_PROPERTIES(pthread_cancelable.c PROPERTIES COMPILE_FLAGS "${CMAKE_C_FLAGS} -DLIBC_ALIAS_PTHREAD_COND_TIMEDWAIT -DLIBC_ALIAS_PTHREAD_COND_WAIT -DLIBC_ALIAS_PTHREAD_JOIN -DLIBC_ALIAS_SIGWAIT")
SET_SOURCE_FILES_PROPERTIES(pthread_cond.c PROPERTIES COMPILE_FLAGS "${CMAKE_C_FLAGS} -DLIBC_ALIAS_PTHREAD_COND_TIMEDWAIT -DLIBC_ALIAS_PTHREAD_COND_INIT -DLIBC_ALIAS_PTHREAD_COND_WAIT")
SET_SOURCE_FILES_PROPERTIES(pthread_rwlock.c PROPERTIES COMPILE_FLAGS "${CMAKE_C_FLAGS} -DLIBC_ALIAS_PTHREAD_RWLOCK_INIT -DLIBC_ALIAS_PTHREAD_RWLOCK_WRLOCK -DLIBC_ALIAS_PTHREAD_RWLOCK_RDLOCK -DLIBC_ALIAS_PTHREAD_RWLOCK_UNLOCK -DLIBC_ALIAS_PTHREAD_RWLOCK_DESTROY -DLIBC_ALIAS_PTHREAD_RWLOCK_TRYRDLOCK -DLIBC_ALIAS_PTHREAD_RWLOCK_TRYWRLOCK")


set(DYLIB_INSTALL_NAME "/usr/lib/system/libsystem_pthread.dylib")

# 32-bit macOS code was linked against the pre-UNIX2003 names (_pthread_join,
# _pthread_cond_wait, ...). Export them as aliases of the $UNIX2003 variants.
# The alias list is only meaningful for the i386 slice; ld64 ignores aliases
# whose base symbol is absent in a slice (it warns once per alias there).
set(pthread_link_flags "")
if (BUILD_TARGET_32BIT)
	set(pthread_link_flags "-Wl,-alias_list,${CMAKE_CURRENT_SOURCE_DIR}/../xcodescripts/pthread-i386.aliases")
endif (BUILD_TARGET_32BIT)

# The ppc slice (opt-in, see cmake/darling_ppc.cmake) has the same sources
add_circular(system_pthread FAT PPC PPC_STRICT
	PPC_SIBLINGS system_kernel system_c system_malloc platform system_dyld compiler_rt
	# the pre-UNIX2003 names (what programs of the 10.4 deployment target and the libstdc++ of the slice bind to)
	PPC_LINK_OPTIONS -alias_list ${CMAKE_CURRENT_SOURCE_DIR}/ppc-aliases.txt
	LINK_FLAGS "${pthread_link_flags}"
	SOURCES
		${pthread_sources}
	SIBLINGS
		platform system_kernel system_dyld system_c
)
#target_link_libraries(system_pthread system_kernel platform)
#make_fat(system_pthread)

install(TARGETS system_pthread DESTINATION libexec/darling/usr/lib/system)

# DYLD variant

add_darling_static_library(pthread_static SOURCES ${pthread_common_sources})
SET_TARGET_PROPERTIES(pthread_static PROPERTIES COMPILE_FLAGS "-DVARIANT_DYLD=1 -DVARIANT_STATIC=1")
make_fat(pthread_static)
add_dependencies(pthread_static ranlib ${APPLE_TARGET_TRIPLET_PRIMARY}-ar)
if (DARLING_PPC)
	darling_ppc_static_library(pthread_static SOURCES ${pthread_common_sources}
		DEFINITIONS -DVARIANT_DYLD=1 -DVARIANT_STATIC=1)
endif ()

