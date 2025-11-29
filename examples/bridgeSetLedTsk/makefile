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

OBJS = ${OBJDIR}/bridgeSetLedTsk.o

ALL = ${BINDIR}/bridgeSetLedTsk

all : $(ALL)

${OBJDIR}/bridgeSetLedTsk.o : ${SRCDIR}/bridgeSetLedTsk.cpp $(INCL)/Bridge.hpp
	$(GPP) $(CPPFLAGS) $(INC) -c $< -o $@

${BINDIR}/bridgeSetLedTsk : ${OBJS}
	$(GPP) $< -o $@ $(LIBS)

clean :
	\rm -f ${OBJDIR}/*.o
	\rm -f ${BINDIR}/bridgeSetLedTsk
