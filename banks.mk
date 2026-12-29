# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := flight screens panel title view
SP_BANK_flight := 17
SP_BANK_screens := 18
SP_BANK_panel := 19
SP_BANK_title := 22
SP_BANK_view := 16
SP_PAGE_NAMES := boot disk shapes motion
SP_PAGE_boot := 40
SP_PAGE_disk := 41
SP_PAGE_shapes := 43
SP_PAGE_motion := 24

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_12_L=0xC000 -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000 -pragma-define:CRT_ORG_BANK_21_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_flight := 
SP_ASSETS_screens := 
SP_ASSETS_panel := 
SP_ASSETS_title := 
SP_ASSETS_view := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_shapes := 
SP_ASSETS_motion := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank flight: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_flight)),$(TMP_DIR)/bank_flight.o)
$(TMP_DIR)/bank_flight.o: $(call sp_lst_files,src/flight/flight.lst) $(SP_ASSETS_flight) $(DEPS) | dirs
	$(SAY) "  CC    bank flight (src/flight/flight.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		$(SP_SRCS_flight) -o$@

# Bank screens: 16K bank 18, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_screens)),$(TMP_DIR)/bank_screens.o)
$(TMP_DIR)/bank_screens.o: $(call sp_lst_files,src/screens/screens.lst) $(SP_ASSETS_screens) $(DEPS) | dirs
	$(SAY) "  CC    bank screens (src/screens/screens.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18 --constsegBANK_18 \
		--datasegBANK_18 --bsssegBANK_18 \
		$(SP_SRCS_screens) -o$@

# Bank panel: 16K bank 19, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_panel)),$(TMP_DIR)/bank_panel.o)
$(TMP_DIR)/bank_panel.o: $(call sp_lst_files,src/panel/panel.lst) $(SP_ASSETS_panel) $(DEPS) | dirs
	$(SAY) "  CC    bank panel (src/panel/panel.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_19 --constsegBANK_19 \
		--datasegBANK_19 --bsssegBANK_19 \
		$(SP_SRCS_panel) -o$@

# Bank title: 16K bank 22, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_title)),$(TMP_DIR)/bank_title.o)
$(TMP_DIR)/bank_title.o: $(call sp_lst_files,src/title/title.lst) $(SP_ASSETS_title) $(DEPS) | dirs
	$(SAY) "  CC    bank title (src/title/title.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_22 --constsegBANK_22 \
		--datasegBANK_22 --bsssegBANK_22 \
		$(SP_SRCS_title) -o$@

# Bank view: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		$(SP_SRCS_view) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@

# Page shapes: 8K page 43 (second half of 16K bank 21), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_shapes)),$(TMP_DIR)/page_shapes.o)
$(TMP_DIR)/page_shapes.o: $(call sp_lst_files,src/shapes/shapes.lst) $(SP_ASSETS_shapes) $(DEPS) | dirs
	$(SAY) "  CC    page shapes (src/shapes/shapes.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_21_H --constsegBANK_21_H \
		--datasegBANK_21_H --bsssegBANK_21_H \
		$(SP_SRCS_shapes) -o$@

# Page motion: 8K page 24 (first half of 16K bank 12), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_motion)),$(TMP_DIR)/page_motion.o)
$(TMP_DIR)/page_motion.o: $(call sp_lst_files,src/motion/motion.lst) $(SP_ASSETS_motion) $(DEPS) | dirs
	$(SAY) "  CC    page motion (src/motion/motion.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_12_L --constsegBANK_12_L \
		--datasegBANK_12_L --bsssegBANK_12_L \
		$(SP_SRCS_motion) -o$@
