CIRCLEHOME = ../..

OBJS = 	kernel/main.o \
		kernel/kernel.o \
		kernel/media.o

LIBS =	$(CIRCLEHOME)/lib/libcircle.a \
		$(CIRCLEHOME)/lib/usb/libusb.a \
		$(CIRCLEHOME)/lib/usb/gadget/libusbgadget.a \
		$(CIRCLEHOME)/addon/display/libdisplay.a

INCLUDE	+= -Iinclude -Ikernel -Idrivers -I../../addon/display

EXTRACLEAN = kernel/*.o kernel/*.d drivers/*.o drivers/*.d

include $(CIRCLEHOME)/Rules.mk

-include $(DEPS)