CC      := gcc
CFLAGS  := -Wall -Wextra -Wpedantic -I.
LDFLAGS := -lm

BUILD_DIR := build

CORE_OBJS := $(BUILD_DIR)/buffer.o $(BUILD_DIR)/camera.o $(BUILD_DIR)/raster.o $(BUILD_DIR)/render.o

TEST_SRCS := test_camera.c test_geom.c test_geom3d.c test_render.c test_draw.c test_3d.c
TEST_EXES := $(addprefix $(BUILD_DIR)/,$(TEST_SRCS:.c=))

# Default: build all tests
all: $(TEST_EXES)

# Ensure build dir exists
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/test_camera: test_camera.c $(CORE_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_geom: test_geom.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_geom3d: test_geom3d.c $(CORE_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_render: test_render.c $(CORE_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_draw: test_draw.c $(CORE_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_3d: test_3d.c $(CORE_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Run all tests
test: $(TEST_EXES)
	@echo "=== Running all tests ==="
	@echo ""
	@for t in $(TEST_EXES); do \
		echo "--- $$t ---"; \
		./$$t || exit 1; \
	done
	@echo "=== All tests passed ==="

test-camera: $(BUILD_DIR)/test_camera
	./$(BUILD_DIR)/test_camera

test-geom: $(BUILD_DIR)/test_geom
	./$(BUILD_DIR)/test_geom

test-geom3d: $(BUILD_DIR)/test_geom3d
	./$(BUILD_DIR)/test_geom3d

test-render: $(BUILD_DIR)/test_render
	./$(BUILD_DIR)/test_render

test-draw: $(BUILD_DIR)/test_draw
	./$(BUILD_DIR)/test_draw

test-3d: $(BUILD_DIR)/test_3d
	./$(BUILD_DIR)/test_3d

# Demo
$(BUILD_DIR)/blip: main.c $(CORE_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) -lraylib

# Run demo
run: $(BUILD_DIR)/blip
	./$(BUILD_DIR)/blip

# Objects
$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Clean
clean:
	rm -rf $(BUILD_DIR)

.PHONY: all test clean test-camera test-geom test-geom3d test-render test-draw test-3d run
