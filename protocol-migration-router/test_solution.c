#include <criterion/criterion.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct migration_router migration_router_t;

extern migration_router_t* router_create(size_t max_endpoints);
extern int router_add_endpoint(migration_router_t *router, const char *endpoint, int initial_backend);
extern int router_migrate_endpoint(migration_router_t *router, const char *endpoint);
extern int router_rollback_endpoint(migration_router_t *router, const char *endpoint);
extern int router_route(migration_router_t *router, const char *endpoint, int *backend_type);
extern int router_get_stats(migration_router_t *router, size_t *legacy_count, size_t *migrated_count);
extern void router_destroy(migration_router_t *router);

Test(router_create, valid_capacity) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    router_destroy(router);
}

Test(router_create, zero_capacity) {
    migration_router_t *router = router_create(0);
    cr_assert_null(router);
}

Test(router_create, capacity_one) {
    migration_router_t *router = router_create(1);
    cr_assert_not_null(router);
    router_destroy(router);
}

Test(router_create, large_capacity) {
    migration_router_t *router = router_create(1000);
    cr_assert_not_null(router);
    router_destroy(router);
}

Test(router_destroy, null_pointer) {
    router_destroy(NULL);
}

Test(router_add_endpoint, null_router) {
    int result = router_add_endpoint(NULL, "/api/test", 0);
    cr_assert_eq(result, -1);
}

Test(router_add_endpoint, null_endpoint) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_add_endpoint(router, NULL, 0);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_add_endpoint, empty_endpoint) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_add_endpoint(router, "", 0);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_add_endpoint, invalid_backend_negative) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_add_endpoint(router, "/api/test", -1);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_add_endpoint, invalid_backend_too_high) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_add_endpoint(router, "/api/test", 2);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_add_endpoint, valid_legacy_backend) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_add_endpoint(router, "/api/users", 0);
    cr_assert_eq(result, 0);
    router_destroy(router);
}

Test(router_add_endpoint, valid_new_backend) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_add_endpoint(router, "/api/products", 1);
    cr_assert_eq(result, 0);
    router_destroy(router);
}

Test(router_add_endpoint, duplicate_endpoint) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result1 = router_add_endpoint(router, "/api/orders", 0);
    cr_assert_eq(result1, 0);
    int result2 = router_add_endpoint(router, "/api/orders", 0);
    cr_assert_eq(result2, -1);
    router_destroy(router);
}

Test(router_add_endpoint, capacity_exceeded) {
    migration_router_t *router = router_create(2);
    cr_assert_not_null(router);
    int result1 = router_add_endpoint(router, "/api/v1", 0);
    cr_assert_eq(result1, 0);
    int result2 = router_add_endpoint(router, "/api/v2", 0);
    cr_assert_eq(result2, 0);
    int result3 = router_add_endpoint(router, "/api/v3", 0);
    cr_assert_eq(result3, -1);
    router_destroy(router);
}

Test(router_add_endpoint, long_endpoint_name) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    char long_endpoint[256];
    for (int i = 0; i < 255; i++) {
        long_endpoint[i] = 'a';
    }
    long_endpoint[255] = '\0';
    int result = router_add_endpoint(router, long_endpoint, 0);
    cr_assert_eq(result, 0);
    router_destroy(router);
}

Test(router_add_endpoint, multiple_different_endpoints) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    int result1 = router_add_endpoint(router, "/api/users", 0);
    int result2 = router_add_endpoint(router, "/api/products", 0);
    int result3 = router_add_endpoint(router, "/api/orders", 1);
    cr_assert_eq(result1, 0);
    cr_assert_eq(result2, 0);
    cr_assert_eq(result3, 0);
    router_destroy(router);
}

Test(router_add_endpoint, case_sensitive) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result1 = router_add_endpoint(router, "/api/users", 0);
    int result2 = router_add_endpoint(router, "/API/users", 0);
    cr_assert_eq(result1, 0);
    cr_assert_eq(result2, 0);
    router_destroy(router);
}

Test(router_migrate_endpoint, null_router) {
    int result = router_migrate_endpoint(NULL, "/api/test");
    cr_assert_eq(result, -1);
}

Test(router_migrate_endpoint, null_endpoint) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_migrate_endpoint(router, NULL);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_migrate_endpoint, endpoint_not_found) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_migrate_endpoint(router, "/api/nonexistent");
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_migrate_endpoint, valid_migration) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/products", 0);
    int result = router_migrate_endpoint(router, "/api/products");
    cr_assert_eq(result, 0);
    router_destroy(router);
}

Test(router_migrate_endpoint, already_on_new_backend) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/orders", 1);
    int result = router_migrate_endpoint(router, "/api/orders");
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_migrate_endpoint, double_migration) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/auth", 0);
    int result1 = router_migrate_endpoint(router, "/api/auth");
    cr_assert_eq(result1, 0);
    int result2 = router_migrate_endpoint(router, "/api/auth");
    cr_assert_eq(result2, -1);
    router_destroy(router);
}

Test(router_migrate_endpoint, multiple_endpoints_migrate_one) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/v1", 0);
    router_add_endpoint(router, "/api/v2", 0);
    int result = router_migrate_endpoint(router, "/api/v1");
    cr_assert_eq(result, 0);
    router_destroy(router);
}

Test(router_rollback_endpoint, null_router) {
    int result = router_rollback_endpoint(NULL, "/api/test");
    cr_assert_eq(result, -1);
}

Test(router_rollback_endpoint, null_endpoint) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_rollback_endpoint(router, NULL);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_rollback_endpoint, endpoint_not_found) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int result = router_rollback_endpoint(router, "/api/nonexistent");
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_rollback_endpoint, valid_rollback) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/users", 0);
    router_migrate_endpoint(router, "/api/users");
    int result = router_rollback_endpoint(router, "/api/users");
    cr_assert_eq(result, 0);
    router_destroy(router);
}

Test(router_rollback_endpoint, already_on_legacy_backend) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/data", 0);
    int result = router_rollback_endpoint(router, "/api/data");
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_rollback_endpoint, rollback_without_migration) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/service", 1);
    int result = router_rollback_endpoint(router, "/api/service");
    cr_assert_eq(result, 0);
    router_destroy(router);
}

Test(router_route, null_router) {
    int backend;
    int result = router_route(NULL, "/api/test", &backend);
    cr_assert_eq(result, -1);
}

Test(router_route, null_endpoint) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int backend;
    int result = router_route(router, NULL, &backend);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_route, null_backend_type) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/test", 0);
    int result = router_route(router, "/api/test", NULL);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_route, endpoint_not_found) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    int backend;
    int result = router_route(router, "/api/missing", &backend);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_route, route_to_legacy_backend) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/legacy", 0);
    int backend;
    int result = router_route(router, "/api/legacy", &backend);
    cr_assert_eq(result, 0);
    cr_assert_eq(backend, 0);
    router_destroy(router);
}

Test(router_route, route_to_new_backend) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/modern", 1);
    int backend;
    int result = router_route(router, "/api/modern", &backend);
    cr_assert_eq(result, 0);
    cr_assert_eq(backend, 1);
    router_destroy(router);
}

Test(router_route, route_after_migration) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/products", 0);
    router_migrate_endpoint(router, "/api/products");
    int backend;
    int result = router_route(router, "/api/products", &backend);
    cr_assert_eq(result, 0);
    cr_assert_eq(backend, 1);
    router_destroy(router);
}

Test(router_route, route_after_rollback) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/orders", 0);
    router_migrate_endpoint(router, "/api/orders");
    router_rollback_endpoint(router, "/api/orders");
    int backend;
    int result = router_route(router, "/api/orders", &backend);
    cr_assert_eq(result, 0);
    cr_assert_eq(backend, 0);
    router_destroy(router);
}

Test(router_get_stats, null_router) {
    size_t legacy, migrated;
    int result = router_get_stats(NULL, &legacy, &migrated);
    cr_assert_eq(result, -1);
}

Test(router_get_stats, null_legacy_count) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    size_t migrated;
    int result = router_get_stats(router, NULL, &migrated);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_get_stats, null_migrated_count) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    size_t legacy;
    int result = router_get_stats(router, &legacy, NULL);
    cr_assert_eq(result, -1);
    router_destroy(router);
}

Test(router_get_stats, empty_router) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    size_t legacy, migrated;
    int result = router_get_stats(router, &legacy, &migrated);
    cr_assert_eq(result, 0);
    cr_assert_eq(legacy, 0);
    cr_assert_eq(migrated, 0);
    router_destroy(router);
}

Test(router_get_stats, only_legacy_endpoints) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/v1", 0);
    router_add_endpoint(router, "/api/v2", 0);
    size_t legacy, migrated;
    int result = router_get_stats(router, &legacy, &migrated);
    cr_assert_eq(result, 0);
    cr_assert_eq(legacy, 2);
    cr_assert_eq(migrated, 0);
    router_destroy(router);
}

Test(router_get_stats, only_new_endpoints) {
    migration_router_t *router = router_create(5);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/v1", 1);
    router_add_endpoint(router, "/api/v2", 1);
    size_t legacy, migrated;
    int result = router_get_stats(router, &legacy, &migrated);
    cr_assert_eq(result, 0);
    cr_assert_eq(legacy, 0);
    cr_assert_eq(migrated, 2);
    router_destroy(router);
}

Test(router_get_stats, mixed_backends) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/users", 0);
    router_add_endpoint(router, "/api/products", 0);
    router_add_endpoint(router, "/api/orders", 1);
    size_t legacy, migrated;
    int result = router_get_stats(router, &legacy, &migrated);
    cr_assert_eq(result, 0);
    cr_assert_eq(legacy, 2);
    cr_assert_eq(migrated, 1);
    router_destroy(router);
}

Test(router_get_stats, after_migration) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/users", 0);
    router_add_endpoint(router, "/api/products", 0);
    router_add_endpoint(router, "/api/orders", 1);
    router_migrate_endpoint(router, "/api/users");
    size_t legacy, migrated;
    int result = router_get_stats(router, &legacy, &migrated);
    cr_assert_eq(result, 0);
    cr_assert_eq(legacy, 1);
    cr_assert_eq(migrated, 2);
    router_destroy(router);
}

Test(router_complex, full_migration_workflow) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/users", 0);
    router_add_endpoint(router, "/api/products", 0);
    int backend1;
    router_route(router, "/api/users", &backend1);
    cr_assert_eq(backend1, 0);
    router_migrate_endpoint(router, "/api/users");
    int backend2;
    router_route(router, "/api/users", &backend2);
    cr_assert_eq(backend2, 1);
    router_destroy(router);
}

Test(router_complex, migration_and_rollback) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/data", 0);
    router_migrate_endpoint(router, "/api/data");
    router_rollback_endpoint(router, "/api/data");
    router_migrate_endpoint(router, "/api/data");
    int backend;
    router_route(router, "/api/data", &backend);
    cr_assert_eq(backend, 1);
    router_destroy(router);
}

Test(router_complex, multiple_endpoints_different_states) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/e1", 0);
    router_add_endpoint(router, "/api/e2", 0);
    router_add_endpoint(router, "/api/e3", 1);
    router_migrate_endpoint(router, "/api/e1");
    int b1, b2, b3;
    router_route(router, "/api/e1", &b1);
    router_route(router, "/api/e2", &b2);
    router_route(router, "/api/e3", &b3);
    cr_assert_eq(b1, 1);
    cr_assert_eq(b2, 0);
    cr_assert_eq(b3, 1);
    router_destroy(router);
}

Test(router_complex, stress_test_many_endpoints) {
    migration_router_t *router = router_create(100);
    cr_assert_not_null(router);
    for (int i = 0; i < 50; i++) {
        char endpoint[32];
        snprintf(endpoint, sizeof(endpoint), "/api/endpoint%d", i);
        int result = router_add_endpoint(router, endpoint, i % 2);
        cr_assert_eq(result, 0);
    }
    size_t legacy, migrated;
    router_get_stats(router, &legacy, &migrated);
    cr_assert_eq(legacy, 25);
    cr_assert_eq(migrated, 25);
    router_destroy(router);
}

Test(router_complex, stats_consistency_after_operations) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    router_add_endpoint(router, "/api/a", 0);
    router_add_endpoint(router, "/api/b", 0);
    router_add_endpoint(router, "/api/c", 0);
    router_migrate_endpoint(router, "/api/a");
    router_migrate_endpoint(router, "/api/b");
    router_rollback_endpoint(router, "/api/a");
    size_t legacy, migrated;
    router_get_stats(router, &legacy, &migrated);
    cr_assert_eq(legacy, 2);
    cr_assert_eq(migrated, 1);
    router_destroy(router);
}
