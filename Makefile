CC      := gcc
CFLAGS  := -Wall -Wextra -Wpedantic -I. -MMD -MP
LDFLAGS := -lm

BUILD_DIR := build

CORE_OBJS := $(BUILD_DIR)/buffer.o $(BUILD_DIR)/camera_rig.o $(BUILD_DIR)/raster.o $(BUILD_DIR)/render.o $(BUILD_DIR)/draw2.o

TEST_NAMES := test_camera test_geom test_geom3d test_render test_draw test_3d
TEST_EXES := $(addprefix $(BUILD_DIR)/,$(TEST_NAMES))

# Default: build all tests
all: $(TEST_EXES)

# Ensure build dir exists
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Every test program is its own object pluse the core objects
$(TEST_EXES): $(BUILD_DIR)/%: $(BUILD_DIR)/%.o $(CORE_OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

# Run all tests
test: $(TEST_EXES)
	@echo "# Running all tests"
	@for t in $(TEST_EXES); do \
		echo "+++ $$t"; \
		./$$t || exit 1; \
		echo ""; \
	done
	@echo "# ALL TESTS PASSED"

# Run one test: make test-camera, make test-geom, ...
test-%: $(BUILD_DIR)/test_%
	./$<

# The demo
$(BUILD_DIR)/blip: $(BUILD_DIR)/main.o $(CORE_OBJS)
	$(CC) -o $@ $^ -lraylib $(LDFLAGS)

# Run demo
run: $(BUILD_DIR)/blip
	./$(BUILD_DIR)/blip

# Objects
$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# The dependency files written by -MMD: which headers each object includes
-include $(wildcard $(BUILD_DIR)/*.d)

# Keep the intermediate .o files instead of deleting them after linking
.SECONDARY:

# Clean
clean:
	rm -rf $(BUILD_DIR)

.PHONY: all test clean run
