# Builds and runs the regression tests; needs only a C++ compiler. They live
# outside src/ because src/configure links every .cpp below src/ into ychat.
CXXFLAGS=-g -O2
OBJDIR=../obj/tests

test: ${OBJDIR}/timr_tick_test
	${OBJDIR}/timr_tick_test

# -Wno-cpp silences the deprecation notice of the hash_map header.
${OBJDIR}/timr_tick_test: timr_tick_test.cpp ../src/time/timr.cpp ../src/time/timr.h
	mkdir -p ${OBJDIR}
	${CXX} ${CXXFLAGS} -Wno-cpp -o $@ timr_tick_test.cpp

.PHONY: test
