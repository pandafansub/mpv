/*
 * This file is part of mpv.
 *
 * mpv is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * mpv is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with mpv.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "libmpv_common.h"

static const char *map_string(mpv_node *map, const char *key)
{
    for (int i = 0; i < map->u.list->num; i++) {
        mpv_node *v = &map->u.list->values[i];
        if (strcmp(map->u.list->keys[i], key) == 0 && v->format == MPV_FORMAT_STRING)
            return v->u.string;
    }
    return NULL;
}

// Checks that sub-lines reports the ASS style of every line.
static void test_sub_lines_style(const char *file, const char *sub)
{
    reload_file(file);
    const char *cmd[] = {"sub-add", sub, "select", NULL};
    command(cmd);

    static const char *const expect[][2] = {
        {"first", "Default"},
        {"sign", "Sign"},
        {"second", "Default"},
    };
    const int n = sizeof(expect) / sizeof(expect[0]);

    mpv_node lines;
    get_property("sub-lines", MPV_FORMAT_NODE, &lines);
    if (lines.format != MPV_FORMAT_NODE_ARRAY)
        fail("sub-lines: expected an array!\n");
    if (lines.u.list->num != n)
        fail("sub-lines: expected %d lines but got %d!\n", n, lines.u.list->num);

    for (int i = 0; i < n; i++) {
        mpv_node *line = &lines.u.list->values[i];
        if (line->format != MPV_FORMAT_NODE_MAP)
            fail("sub-lines[%d]: expected a map!\n", i);
        const char *text = map_string(line, "text");
        const char *style = map_string(line, "style");
        if (!text || strcmp(text, expect[i][0]) != 0)
            fail("sub-lines[%d]/text: expected '%s' but got '%s'!\n",
                 i, expect[i][0], text ? text : "(none)");
        if (!style || strcmp(style, expect[i][1]) != 0)
            fail("sub-lines[%d]/style: expected '%s' but got '%s'!\n",
                 i, expect[i][1], style ? style : "(none)");
    }
    mpv_free_node_contents(&lines);
}

int main(int argc, char *argv[])
{
    if (argc != 3)
        return 1;

    ctx = mpv_create();
    if (!ctx)
        return 1;

    atexit(exit_cleanup);

    initialize();

    const char *fmt = "================ TEST: %s ================\n";
    printf(fmt, "test_sub_lines_style");
    set_property_string("pause", "yes");
    test_sub_lines_style(argv[1], argv[2]);
    printf("================ SHUTDOWN ================\n");

    command_string("quit");
    while (wrap_wait_event()->event_id != MPV_EVENT_SHUTDOWN) {}

    return 0;
}
