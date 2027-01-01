// SPDX-License-Identifier: MIT
// Model anonymous, fully wired VM areas only. No driver or user mapping.
static constexpr team_id B_SYSTEM_TEAM=2;
static team_id ramTeam=47;
static team_id team_get_current_team_id() { return ramTeam; }
struct area_info {
    int area,team,lock;
    void* address;
    size_t size;
    uint32_t protection;
};
struct physical_entry { uint64_t address,size; };
alignas(4096) static uint8_t ramBytes[2][kLength];
static area_info ramInfo[2];
static unsigned ramAlloc=0,ramFrees=0,ramMaps=0;
enum class Fault { None, NoArea, Team, Shared, ReadOnly, Unlock, Size, Address,
    Page, Zero, Align, Short, High, SelfAlias, Alias, Panel, Abandon };
static Fault fault=Fault::None;

static int32_t create_area(const char*,void** cpu,uint32_t spec,size_t bytes,
    uint32_t lock,uint32_t flags)
{
    assert(spec==B_ANY_KERNEL_ADDRESS && bytes==kLength && lock==B_FULL_LOCK);
    assert(flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
    unsigned i=ramAlloc++;
    assert(i<2);
    if (i && fault==Fault::NoArea) return B_ERROR;
    *cpu=ramBytes[i];
    ramInfo[i]={int(81+i),B_SYSTEM_TEAM,B_FULL_LOCK,*cpu,kLength,flags};
    return 81+i;
}
static status_t get_area_info(int32_t id,area_info* out)
{
    assert(id==81 || id==82);
    *out=ramInfo[id-81];
    if (id==82) switch(fault) {
        case Fault::Team: ++out->team; break;
        case Fault::Shared: out->protection|=B_SHARED_AREA; break;
        case Fault::ReadOnly: out->protection=B_KERNEL_READ_AREA; break;
        case Fault::Unlock: out->lock=0; break;
        case Fault::Size: --out->size; break;
        case Fault::Address: out->address=ramBytes[0]; break;
        default: break;
    }
    return B_OK;
}
static status_t get_memory_map(void* at,size_t size,physical_entry* entry,int count)
{
    const uintptr_t offset=uintptr_t(at)-uintptr_t(ramBytes);
    assert(offset<sizeof(ramBytes) && !(offset&4095) && size==4096 && count==1);
    ++ramMaps;
    *entry={0x20000000+offset,4096};
    if (offset==sizeof(ramBytes)-4096) switch(fault) {
        case Fault::Page: return B_ERROR;
        case Fault::Zero: entry->address=0; break;
        case Fault::Align: ++entry->address; break;
        case Fault::Short: --entry->size; break;
        case Fault::High: entry->address=1ull<<39; break;
        case Fault::SelfAlias: entry->address-=4096; break;
        case Fault::Alias: entry->address-=kLength; break;
        case Fault::Panel: entry->address=kBase; break;
        default: break;
    }
    return B_OK;
}
static int32_t delete_area(int32_t id)
{
    if (id<81 || id>82) return -1;
    if (fault==Fault::Abandon && id==82) return B_BUSY;
    assert(ramInfo[id-81].area==id);
    ramInfo[id-81].area=-1;
    ++ramFrees;
    return B_OK;
}
