/******************** 配置区 ********************/
#define VIEW_CONFIG_OID 1,3,6,1,4,1,38714,1,5,3,1  // 对应 viewConfigEntry
static oid view_config_oid[] = { VIEW_CONFIG_OID };
#define TABLE_OID_LEN OID_LENGTH(view_config_oid)

/******************** 数据结构 ********************/
typedef struct {
    netsnmp_index index;  // 必须作为第一个成员
    struct {
        int     viewIndex;    // Integer32(1..10)
        char    viewName[21]; // OCTET STRING(SIZE(0..20))
        int     viewType;     // INTEGER { included(0), excluded(1) }
        char    viewOID[51];  // OCTET STRING(SIZE(0..50))
        int     rowStatus;    // RowStatus
    } row;
} ViewConfigEntry;

enum column_numbers {
    COLUMN_VIEW_INDEX = 1,  // viewConfigEntry 1
    COLUMN_VIEW_NAME,       // 2
    COLUMN_VIEW_TYPE,       // 3
    COLUMN_VIEW_OID,        // 4
    COLUMN_ROW_STATUS       // 5
};

