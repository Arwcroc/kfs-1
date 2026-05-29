# NAME        =   myos.bin

# ASM_SRCS    =   boot.s
# C_SRCS      =   kernel.c
# LD_SCRIPT   =   linker.ld

# ASM_OBJS    =   $(ASM_SRCS:.s=.o)
# C_OBJS      =   $(C_SRCS:.c=.o)
# OBJS        =   $(ASM_OBJS) $(C_OBJS)

# AS          =   i686-elf-as
# CC          =   i686-elf-gcc

# CFLAGS      =  -std=gnu99 -ffreestanding -O2 -Wall -Wextra \
#                 -fno-builtin -fno-exceptions -fno-stack-protector -nostdlib -nodefaultlibs

# RM			=	rm -f

# CLEAN		=	clean

# all: $(NAME)

# %.o: %.s
# 	$(AS) $< -o $@

# %.o: %.c
# 	$(CC) $(CFLAGS) -c $< -o $@

# $(NAME): $(OBJS) $(LD_SCRIPT)
# 	$(CC) -T $(LD_SCRIPT) -o $(NAME) -ffreestanding -O2 -nostdlib $(OBJS) -lgcc

# run: $(NAME)
# 	qemu-system-i386 --kernel $(NAME)

# clean:
# 	$(RM) $(OBJS)

# fclean: clean
# 	$(RM) $(NAME)

# re: fclean all

# .PHONY: all clean fclean re

.DEFAULT_GOAL := help

######### Sources #########

S_SOURCES	= boot.s
C_SOURCES   = \
    src/kernel/kernel.c \
    src/kernel/keyboard.c \
    src/drivers/vga.c \
    src/lib/stdio.c
LD_SOURCE   = linker.ld
GRUB_SOURCE = grub.cfg

HEADER	=				# HEADER FILES HERE

HEADERS_DIRECTORIES = include/ include/kernel/ include/drivers/ include/lib/	# HEADERS DIRECTORIES, DON'T FORGET THE TRAILING /

######### Details #########

NAME	=	avocaDOS
BIN     =   $(NAME).bin
ISO     =   $(NAME).iso

S_SOURCES_EXTENSION = s
C_SOURCES_EXTENSION = c

######### Compilation #########

TARGET      =   i686

LINKER		= 	$(TARGET)-elf-ld
S_COMPILE	=	$(TARGET)-elf-as
C_COMPILE	=	$(TARGET)-elf-gcc
DELETE		=	rm -f

GRUB_MKRESCUE        =   $(TARGET)-elf-grub-mkrescue
GRUB_FILE            =   $(TARGET)-elf-grub-file

QEMU_TARGET =   i386
QEMU        =   qemu-system-$(QEMU_TARGET)
QEMU_FLAGS  =

C_FLAGS		=	-Wall -Werror -Wextra -pedantic -std=gnu99 \
				-ffreestanding -O2 \
				-fno-builtin -fno-exceptions -nostdlib -nodefaultlibs \
				-Iinclude

S_FLAGS		=

######### Additional Paths #########

vpath	%.h $(HEADERS_DIRECTORIES)

# ################################### #
#        DO NOT ALTER FURTHER!        #
# ################################### #

######### Additional Paths #########

vpath	%.o $(OBJS_DIR)
vpath	%.d $(DEPS_DIR)

######### Macros #########

BUILD_DIR = build
OBJS_DIR	= $(BUILD_DIR)/.objs/
DEPS_DIR	= $(BUILD_DIR)/.deps/
ISO_DIR     = $(BUILD_DIR)/isodir

C_OBJS	=	$(addprefix $(OBJS_DIR), $(C_SOURCES:.$(C_SOURCES_EXTENSION)=.o))
C_DEPS	=	$(addprefix $(DEPS_DIR), $(C_SOURCES:.$(C_SOURCES_EXTENSION)=.d))

S_OBJS	=	$(addprefix $(OBJS_DIR), $(S_SOURCES:.$(S_SOURCES_EXTENSION)=.o))

#########  Rules  #########

all:	$(OBJS_DIR) $(DEPS_DIR) $(ISO) ## Compile binary and create iso

$(NAME): $(BIN)

$(BIN):	$(LD_SOURCE) $(S_OBJS) $(C_OBJS)
			$(C_COMPILE) $(C_FLAGS) -T $^ -o $@

$(ISO): $(BIN) $(GRUB_SOURCE)
	@mkdir -p $(ISO_DIR)/boot/grub
	cp $(BIN) $(ISO_DIR)/boot/$(BIN)
	cp $(GRUB_SOURCE) $(ISO_DIR)/boot/grub/$(GRUB_SOURCE)
	$(GRUB_MKRESCUE) -o $@ $(ISO_DIR)

bin: $(ISO) ## Compile binary kernel

iso: $(ISO) ## Create bootable iso

test: $(BIN) ## Run tests
			@make --no-print-directory check_multiboot

run: $(BIN) ## Run the kernel bin in QEMU
	$(QEMU) $(QEMU_FLAGS) --kernel $(BIN)

run_iso: $(ISO) ## Run the kernel iso in QEMU
	$(QEMU) $(QEMU_FLAGS) --cdrom $(ISO)

clean: clean_deps clean_objs ## Delete object files

fclean:	clean clean_bin clean_iso ## Delete object files and binary
	$(DELETE) -r $(BUILD_DIR)

re:	fclean ## Delete object files and binary, then recompile all
			@make --no-print-directory all

#########  Sub Rules  #########

objs:	$(OBJS_DIR) $(DEPS_DIR) $(OBJS) ## Compile object files

asm: $(S_OBJS) ## Compile object files from asm files

c: $(C_OBJS) ## Compile object files from C files

clean_deps:
			$(DELETE) -r $(DEPS_DIR)
clean_objs:
			$(DELETE) -r $(OBJS_DIR)
clean_isodir:
			$(DELETE) -r $(ISO_DIR)
clean_bin:
			$(DELETE) $(BIN)
clean_iso:
			$(DELETE) $(ISO)

check_multiboot: $(BIN) ## Check if multiboot is properly set
	@if $(GRUB_FILE) --is-x86-multiboot $^; then\
	  echo "$^: multiboot confirmed";\
	else\
	  echo "$^ is not multiboot"; fi

help: ## Print this help
	@awk 'BEGIN {FS = ":.*?## "} /^[a-zA-Z_-]+:.*?## / {printf "\033[36m%-30s\033[0m %s\n", $$1, $$2}' $(MAKEFILE_LIST)

#########  Other Rules  #########

$(OBJS_DIR):
					@mkdir -p $(OBJS_DIR)

$(DEPS_DIR):
					@mkdir -p $(DEPS_DIR)

$(OBJS_DIR)%.o:	%.$(C_SOURCES_EXTENSION)
			@mkdir -p $(OBJS_DIR)$(dir $<)
			@mkdir -p $(DEPS_DIR)$(dir $<)
			$(C_COMPILE) $(C_FLAGS) \
			-MMD -MP -MF $(DEPS_DIR)$*.d \
			-c $< -o $@

$(OBJS_DIR)%.o:	%.$(S_SOURCES_EXTENSION)
			@mkdir -p $(OBJS_DIR)$(dir $<)
			$(S_COMPILE) $(S_FLAGS) -c $< -o $@

.PHONY:	all clean fclean re help $(NAME)

#########  Includes  #########

-include $(C_DEPS)
