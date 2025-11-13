#include <stddef.h>
#include <stdint.h>

typedef struct migration_router {
    size_t max_endpoints;
    size_t count;
} migration_router_t;

migration_router_t* router_create(size_t max_endpoints) {
    (void)max_endpoints;
    return NULL;
}

int router_add_endpoint(migration_router_t *router, const char *endpoint, int initial_backend) {
    (void)router;
    (void)endpoint;
    (void)initial_backend;
    return -1;
}

int router_migrate_endpoint(migration_router_t *router, const char *endpoint) {
    (void)router;
    (void)endpoint;
    return -1;
}

int router_rollback_endpoint(migration_router_t *router, const char *endpoint) {
    (void)router;
    (void)endpoint;
    return -1;
}

int router_route(migration_router_t *router, const char *endpoint, int *backend_type) {
    (void)router;
    (void)endpoint;
    (void)backend_type;
    return -1;
}

int router_get_stats(migration_router_t *router, size_t *legacy_count, size_t *migrated_count) {
    (void)router;
    (void)legacy_count;
    (void)migrated_count;
    return -1;
}

void router_destroy(migration_router_t *router) {
    (void)router;
}
