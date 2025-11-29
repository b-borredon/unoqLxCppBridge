INCL = ../../
INC = -I../../include -I$(INCL) -I.

BINDIR = bin
OBJDIR = obj
SRCDIR = ./

DEF =

LIB = ../../lib
LIBS = -lmsgpack-c -lpthread

GPP = g++
CPPFLAGS = -O2 -Wunused-variable

OBJS = ${OBJDIR}/bridgeSetLed.o

ALL = ${BINDIR}/bridgeSetLed

all : $(ALL)

${OBJDIR}/bridgeSetLed.o : ${SRCDIR}/bridgeSetLed.cpp $(INCL)/Bridge.hpp
	$(GPP) $(CPPFLAGS) $(INC) -c $< -o $@

${BINDIR}/bridgeSetLed : ${OBJS}
	$(GPP) $< -o $@ $(LIBS)

clean :
	\rm -f ${OBJDIR}/*.o
	\rm -f ${BINDIR}/bridgeSetLed
