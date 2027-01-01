// SPDX-License-Identifier: MIT
#include <sys/stat.h>
using team_id=int32_t;
static int team_get_current_team_id();
struct team_info {
    team_id team;
    int64_t start_time;
    int32 image_count;
    char args[64];
};
constexpr int B_APP_IMAGE=9;
struct image_info {
    int32 id,type;
    void* text;
    int32 text_size;
    char name[64];
    dev_t device;
    ino_t node;
};
static status_t get_team_info(team_id t,team_info* info)
{
    *info={t,1234,1,"/system/servers/app_server"};
    if (injection("args")) info->args[0]='?';
    if (injection("restart")) ++info->start_time;
    return B_OK;
}
static status_t get_next_image_info(team_id,int32*,image_info* app)
{
    *app={10,B_APP_IMAGE,app,1000,"/boot/system/servers/app_server",123,3456};
    if (injection("image")) ++app->id;
    if (injection("path")) app->name[0]='?';
    return B_OK;
}
static status_t vfs_read_stat(int,const char*,bool,struct stat* st,bool)
{
    st->st_mode=S_IFREG|0111;
    st->st_dev=123;
    st->st_ino=injection("node") ? 1234:3456;
    return B_OK;
}
