
/******************** 配置区 ********************/
#define VIEW_TABLE_OID 1,3,6,1,4,1,38714,1,5,3  

/******************** 数据结构 ********************/
typedef struct {
    int id;
    char name[100];
    char oid[100];
    int type;
} ViewTableRow;

typedef struct {
    netsnmp_index index;  // 必须作为第一个成员
    ViewTableRow row;
} ViewTableEntry;

/******************** 全局变量 ********************/
static pthread_mutex_t db_mutex = PTHREAD_MUTEX_INITIALIZER;
static oid view_table_oid[] = { VIEW_TABLE_OID };
#define TABLE_OID_LEN OID_LENGTH(view_table_oid)

enum column_numbers {
    COLUMN_ID = 1,
    COLUMN_NAME,
    COLUMN_TYPE,
    COLUMN_OID,
    COLUMN_ROW_STATUS
};