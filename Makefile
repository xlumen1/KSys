include config.mk

ALL_SRC := $(shell find $(SRC) -type f -name "*.c") \
		   $(shell find $(SRC) -type f -name "*.s") \
		   $(shell find $(SRC) -type f -name "*.cpp")

ALL_OBJ := $(patsubst $(SRC)/%.c,$(BUILD)/%.o,$(filter %.c,$(ALL_SRC))) \
		   $(patsubst $(SRC)/%.s,$(BUILD)/%.o,$(filter %.s,$(ALL_SRC))) \
		   $(patsubst $(SRC)/%.cpp,$(BUILD)/%.o,$(filter %.cpp,$(ALL_SRC)))

C_SRC   := $(filter %.c %.cpp,$(ALL_SRC))
ASM_SRC := $(filter %.s,$(ALL_SRC))
C_HDRS  := $(shell find $(INCLUDE) -type f -name "*.h") \
		   $(shell find $(INCLUDE) -type f -name "*.hpp")

.PHONY: build clean test tidy

build: $(BINARY)

clean:
	rm -rf $(BUILD) $(DIST) $(TEST)
	make -C vendor/kboot clean

test: $(BINARY) $(OVMF_VARS) $(LOADER)
	mkdir -p $(TEST)/img/KBOOT $(TEST)/img/EFI/BOOT
	@cp $(BINARY) $(TEST)/img/KBOOT/$(NAME)
	@printf "CP        $(NAME) -> EFI:\\KBOOT\\$(NAME)\n"
	@cp $(LOADER_PATH) $(TEST)/img/EFI/BOOT/$(LOADER)
	@printf "CP        $(LOADER) -> EFI:\\EFI\\BOOT\\$(LOADER)\n"
	qemu-system-x86_64 \
		-enable-kvm \
		-cpu host \
		-m 4G \
		-drive if=pflash,format=raw,readonly=on,file=$(OVMF_PATH)/$(OVMF_CODE) \
		-drive if=pflash,format=raw,file=$(TEST)/$(OVMF_VARS) \
		-drive file=fat:rw:$(TEST)/img,format=raw,id=bootdrive,if=none \
		-device virtio-blk-pci,drive=bootdrive,bootindex=1

debug: $(BINARY) $(OVMF_VARS) $(LOADER)
	mkdir -p $(TEST)/img/KBOOT $(TEST)/img/EFI/BOOT
	@cp $(BINARY) $(TEST)/img/KBOOT/$(NAME)
	@printf "CP        $(NAME) -> EFI:\\KBOOT\\$(NAME)\n"
	@cp $(LOADER_PATH) $(TEST)/img/EFI/BOOT/$(LOADER)
	@printf "CP        $(LOADER) -> EFI:\\EFI\\BOOT\\$(LOADER)\n"
	qemu-system-x86_64 \
		-enable-kvm \
		-cpu host \
		-m 4G \
		-s -S \
		-drive if=pflash,format=raw,readonly=on,file=$(OVMF_PATH)/$(OVMF_CODE) \
		-drive if=pflash,format=raw,file=$(TEST)/$(OVMF_VARS) \
		-drive file=fat:rw:$(TEST)/img,format=raw,id=bootdrive,if=none \
		-device virtio-blk-pci,drive=bootdrive,bootindex=1 &
	gdb $(INTERMEDIATE) --silent -ex "target remote localhost:1234"

tidy:
	clang-tidy $(C_SRC)
	clang-format -i $(C_SRC) $(C_HDRS)
	for f in $(ASM_SRC); do \
		awk -f util/fmt-asm.awk "$$f" > "$$f.tmp" && mv "$$f.tmp" "$$f"; \
	done

# -----

$(BINARY): $(INTERMEDIATE)
	@mkdir -p $(dir $@)
	@$(CPY) -O binary --set-section-flags .bss=alloc,load,contents $< $@
	@printf "OBJCOPY   $(notdir $<) -> $(notdir $@)\n"

$(INTERMEDIATE): $(ALL_OBJ) 
	@mkdir -p $(dir $@)
	@$(LD) $(LDFLAGS) -o $@ $(ALL_OBJ)
	@printf "LD        $(notdir $@)\n"

$(BUILD)/%.o: $(SRC)/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(CCFLAGS) $< -o $@
	@printf "CC        $(notdir $<)\n"

$(BUILD)/%.o: $(SRC)/%.s
	@mkdir -p $(dir $@)
	@$(AS) $(ASFLAGS) $< -o $@
	@printf "AS        $(notdir $<)\n"

$(BUILD)/%.o: $(SRC)/%.cpp
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $< -o $@
	@printf "CXX       $(notdir $<)\n"

# -----

$(OVMF_VARS):
	@mkdir -p $(TEST)
	@cp $(OVMF_PATH)/$(OVMF_VARS) $(TEST)/$(OVMF_VARS)

$(LOADER):
	@make -C vendor/kboot all
	@mkdir -p $(TEST)/img/KBOOT $(TEST)/img/EFI/BOOT
	@cp $(LOADER_PATH) $(TEST)/img/EFI/BOOT/$(LOADER)
