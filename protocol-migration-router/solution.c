#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct endpoint_entry {
    char *endpoint;
    int backend_type;
} endpoint_entry_t;

typedef struct migration_router {
    endpoint_entry_t *entries;
    size_t max_endpoints;
    size_t count;
} migration_router_t;

static char* string_duplicate(const char *str) {
    if (!str) {
        return NULL;
    }
    size_t len = strlen(str);
    char *dup = malloc(len + 1);
    if (!dup) {
        return NULL;
    }
    memcpy(dup, str, len + 1);
    return dup;
}

static int find_endpoint_index(migration_router_t *router, const char *endpoint) {
    for (size_t i = 0; i < router->count; i++) {
        if (strcmp(router->entries[i].endpoint, endpoint) == 0) {
            return (int)i;
        }
    }
    return -1;
}

migration_router_t* router_create(size_t max_endpoints) {
    if (max_endpoints == 0) {
        return NULL;
    }

    migration_router_t *router = malloc(sizeof(migration_router_t));
    if (!router) {
        return NULL;
    }

    router->entries = calloc(max_endpoints, sizeof(endpoint_entry_t));
    if (!router->entries) {
        free(router);
        return NULL;
    }

    router->max_endpoints = max_endpoints;
    router->count = 0;

    return router;
}

int router_add_endpoint(migration_router_t *router, const char *endpoint, int initial_backend) {
    if (!router) {
        return -1;
    }

    if (!endpoint) {
        return -1;
    }

    if (endpoint[0] == '\0') {
        return -1;
    }

    if (initial_backend != 0 && initial_backend != 1) {
        return -1;
    }

    if (router->count >= router->max_endpoints) {
        return -1;
    }

    size_t len = strlen(endpoint);
    if (len > 255) {
        return -1;
    }

    if (find_endpoint_index(router, endpoint) != -1) {
        return -1;
    }

    char *endpoint_copy = string_duplicate(endpoint);
    if (!endpoint_copy) {
        return -1;
    }

    router->entries[router->count].endpoint = endpoint_copy;
    router->entries[router->count].backend_type = initial_backend;
    router->count++;

    return 0;
}

int router_migrate_endpoint(migration_router_t *router, const char *endpoint) {
    if (!router) {
        return -1;
    }

    if (!endpoint) {
        return -1;
    }

    int index = find_endpoint_index(router, endpoint);
    if (index == -1) {
        return -1;
    }

    if (router->entries[index].backend_type != 0) {
        return -1;
    }

    router->entries[index].backend_type = 1;
    return 0;
}

int router_rollback_endpoint(migration_router_t *router, const char *endpoint) {
    if (!router) {
        return -1;
    }

    if (!endpoint) {
        return -1;
    }

    int index = find_endpoint_index(router, endpoint);
    if (index == -1) {
        return -1;
    }

    if (router->entries[index].backend_type != 1) {
        return -1;
    }

    router->entries[index].backend_type = 0;
    return 0;
}

int router_route(migration_router_t *router, const char *endpoint, int *backend_type) {
    if (!router) {
        return -1;
    }

    if (!endpoint) {
        return -1;
    }

    if (!backend_type) {
        return -1;
    }

    int index = find_endpoint_index(router, endpoint);
    if (index == -1) {
        return -1;
    }

    *backend_type = router->entries[index].backend_type;
    return 0;
}

int router_get_stats(migration_router_t *router, size_t *legacy_count, size_t *migrated_count) {
    if (!router) {
        return -1;
    }

    if (!legacy_count) {
        return -1;
    }

    if (!migrated_count) {
        return -1;
    }

    size_t legacy = 0;
    size_t migrated = 0;

    for (size_t i = 0; i < router->count; i++) {
        if (router->entries[i].backend_type == 0) {
            legacy++;
        } else {
            migrated++;
        }
    }

    *legacy_count = legacy;
    *migrated_count = migrated;

    return 0;
}

void router_destroy(migration_router_t *router) {
    if (!router) {
        return;
    }

    for (size_t i = 0; i < router->count; i++) {
        free(router->entries[i].endpoint);
    }

    free(router->entries);
    free(router);
}
