/*
 * JSON in and out with the json library of Zephyr. A table of descriptors names the members
 * of a C structure; the library fills the structure from a text and writes a text from it.
 */
#include <string.h>
#include <zephyr/data/json.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#define PERIOD_MIN_MS 10
#define PERIOD_MAX_MS 10000

/* period_ms is 64 bits wide so that a large number arrives whole and fails the range check. */
struct command {
	const char *cmd;
	int64_t period_ms;
};

struct status {
	const char *device;
	int32_t period_ms;
};

static const struct json_obj_descr command_descr[] = {
	JSON_OBJ_DESCR_PRIM(struct command, cmd, JSON_TOK_STRING),
	JSON_OBJ_DESCR_PRIM(struct command, period_ms, JSON_TOK_INT64),
};

static const struct json_obj_descr status_descr[] = {
	JSON_OBJ_DESCR_PRIM(struct status, device, JSON_TOK_STRING),
	JSON_OBJ_DESCR_PRIM(struct status, period_ms, JSON_TOK_NUMBER),
};

/* The bits of the result of json_obj_parse(), in the order of command_descr. */
#define FOUND_CMD    BIT(0)
#define FOUND_PERIOD BIT(1)

/* The parser writes into the text: it puts a zero at the end of each string. */
static const char *handle(char *text, size_t len, int32_t *period_ms)
{
	struct command c = {0};
	int64_t found = json_obj_parse(text, len, command_descr, ARRAY_SIZE(command_descr), &c);

	if (found < 0) {
		printk("  json_obj_parse returned %d\n", (int)found);
		return "not accepted";
	}
	if ((found & FOUND_CMD) == 0 || strcmp(c.cmd, "set_period") != 0) {
		return "unknown command";
	}
	if ((found & FOUND_PERIOD) == 0) {
		return "period_ms is missing";
	}
	if (c.period_ms < PERIOD_MIN_MS || c.period_ms > PERIOD_MAX_MS) {
		return "period_ms is out of range";
	}
	*period_ms = (int32_t)c.period_ms;
	return "accepted";
}

int main(void)
{
	static const char *const input[] = {
		"{\"cmd\":\"set_period\",\"period_ms\":250}",
		"{\"cmd\":\"set_period\",\"period_ms\":2",
		"{\"cmd\":\"set_period\",\"period_ms\":\"fast\"}",
		"{\"cmd\":\"set_period\",\"period_ms\":4294967546}",
		"{\"cmd\":\"set_period\"}",
		"{\"cmd\":\"reboot\"}",
	};
	static char text[96];
	static char reply[64];
	int32_t period_ms = 1000;
	size_t unused;
	int ret;

	for (size_t i = 0; i < ARRAY_SIZE(input); i++) {
		size_t len = strlen(input[i]);

		memcpy(text, input[i], len + 1);
		printk("rx: %s\n", text);
		printk("  result: %s\n", handle(text, len, &period_ms));
	}

	struct status s = {.device = "node7", .period_ms = period_ms};

	ret = json_obj_encode_buf(status_descr, ARRAY_SIZE(status_descr), &s, reply, sizeof(reply));
	printk("tx: %s\n", ret == 0 ? reply : "(failed)");

	char small[24];

	ret = json_obj_encode_buf(status_descr, ARRAY_SIZE(status_descr), &s, small, sizeof(small));
	printk("24 byte buffer: json_obj_encode_buf returned %d\n", ret);

	s.device = "pump \"A\"";
	ret = json_obj_encode_buf(status_descr, ARRAY_SIZE(status_descr), &s, reply, sizeof(reply));
	printk("device name with quotes: %s\n", ret == 0 ? reply : "(failed)");

	if (k_thread_stack_space_get(k_current_get(), &unused) == 0) {
		printk("main stack: %u of %u bytes never used\n", (unsigned int)unused,
		       CONFIG_MAIN_STACK_SIZE);
	}
	return 0;
}
