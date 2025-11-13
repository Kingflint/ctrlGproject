# Protocol Migration Router

## Problem Description

You are tasked with implementing a protocol migration router that manages the gradual transition from legacy SOAP backend services to modern REST and GraphQL endpoints without service downtime. The router maintains endpoint migration state and dynamically routes incoming requests to the appropriate backend system based on current migration status.

The router must track multiple endpoints simultaneously, each with its own migration state. Endpoints can be in one of four states: not registered, registered on legacy backend, migrated to new backend, or rolled back to legacy backend. The system must handle state transitions correctly and route requests based on current endpoint state.

Your implementation must manage all necessary data structures and memory within the router itself. The router is created with a maximum capacity and must track all endpoints, their current backend assignment, and migration statistics.

## Function Signatures

```c
typedef struct migration_router migration_router_t;

migration_router_t* router_create(size_t max_endpoints);

int router_add_endpoint(migration_router_t *router, const char *endpoint, int initial_backend);

int router_migrate_endpoint(migration_router_t *router, const char *endpoint);

int router_rollback_endpoint(migration_router_t *router, const char *endpoint);

int router_route(migration_router_t *router, const char *endpoint, int *backend_type);

int router_get_stats(migration_router_t *router, size_t *legacy_count, size_t *migrated_count);

void router_destroy(migration_router_t *router);
```

### Memory Ownership

- `router_create`: Allocates and returns a new router. Caller must call `router_destroy` to free.
- `router_add_endpoint`: Router makes internal copy of endpoint string. Caller retains ownership of input.
- All functions: Caller retains ownership of all input parameters except where explicitly transferred.
- `router_destroy`: Frees all memory associated with router. Passing NULL is safe (no-op).

### Backend Types

- `0`: Legacy SOAP backend
- `1`: New REST/GraphQL backend

## Input

### router_create
- `max_endpoints`: Maximum number of endpoints the router can manage. Must be greater than 0. Returns NULL if invalid.

### router_add_endpoint
- `router`: Pointer to router instance. Must not be NULL.
- `endpoint`: Null-terminated string representing endpoint path (e.g., "/api/users", "/services/auth"). Must not be NULL or empty. Maximum length 255 characters.
- `initial_backend`: Backend type (0 for legacy, 1 for new). Must be 0 or 1.
- Returns 0 on success, -1 on error (NULL parameters, empty string, invalid backend type, endpoint already exists, or router at capacity).

### router_migrate_endpoint
- `router`: Pointer to router instance. Must not be NULL.
- `endpoint`: Null-terminated string of endpoint to migrate. Must not be NULL.
- Transitions endpoint from legacy backend (0) to new backend (1).
- Returns 0 on success, -1 on error (NULL parameters, endpoint not found, or endpoint not currently on legacy backend).

### router_rollback_endpoint
- `router`: Pointer to router instance. Must not be NULL.
- `endpoint`: Null-terminated string of endpoint to rollback. Must not be NULL.
- Transitions endpoint from new backend (1) back to legacy backend (0).
- Returns 0 on success, -1 on error (NULL parameters, endpoint not found, or endpoint not currently on new backend).

### router_route
- `router`: Pointer to router instance. Must not be NULL.
- `endpoint`: Null-terminated string of endpoint to route. Must not be NULL.
- `backend_type`: Output parameter to receive backend type (0 or 1). Must not be NULL.
- Returns 0 on success, -1 on error (NULL parameters or endpoint not found).
- On success, writes current backend type to `*backend_type`.

### router_get_stats
- `router`: Pointer to router instance. Must not be NULL.
- `legacy_count`: Output parameter to receive count of endpoints on legacy backend. Must not be NULL.
- `migrated_count`: Output parameter to receive count of endpoints on new backend. Must not be NULL.
- Returns 0 on success, -1 on error (NULL parameters).
- On success, writes counts to output parameters.

### router_destroy
- `router`: Pointer to router instance. Passing NULL is safe (no-op).
- Frees all memory associated with router including internal endpoint data.

## Output

### router_create
- Returns pointer to newly allocated router on success.
- Returns NULL if `max_endpoints` is 0 or memory allocation fails.

### router_add_endpoint
- Returns 0 if endpoint successfully added.
- Returns -1 if: router is NULL, endpoint is NULL, endpoint is empty string, initial_backend is not 0 or 1, endpoint already exists, or router is at capacity.

### router_migrate_endpoint
- Returns 0 if endpoint successfully migrated from backend 0 to backend 1.
- Returns -1 if: router is NULL, endpoint is NULL, endpoint not found, or endpoint is not currently on backend 0.

### router_rollback_endpoint
- Returns 0 if endpoint successfully rolled back from backend 1 to backend 0.
- Returns -1 if: router is NULL, endpoint is NULL, endpoint not found, or endpoint is not currently on backend 1.

### router_route
- Returns 0 and sets `*backend_type` to current backend (0 or 1) if endpoint found.
- Returns -1 if: router is NULL, endpoint is NULL, backend_type pointer is NULL, or endpoint not found.

### router_get_stats
- Returns 0 and sets `*legacy_count` and `*migrated_count` to current counts.
- Returns -1 if: router is NULL, legacy_count is NULL, or migrated_count is NULL.

### router_destroy
- No return value. Safe to call with NULL pointer.

## Constraints

- Maximum endpoint string length: 255 characters (not including null terminator)
- Endpoint strings are case-sensitive
- Endpoints are compared using exact string matching
- No duplicate endpoints allowed
- Backend type must be 0 or 1
- Migration only allowed from backend 0 to backend 1
- Rollback only allowed from backend 1 to backend 0
- All memory must be properly managed (no leaks)
- Router capacity is fixed at creation time

## Available Libraries

- Standard C library (libc) - string.h, stddef.h, stdint.h, stdlib.h
- No external libraries required

## Testing Framework

Uses Criterion testing framework (2.3.3). Tests are in `test_solution.c`. Functions are declared in `base.c` and implemented in `solution.c`. Tests verify correctness through direct function calls.

Example test structure:

```c
#include <criterion/criterion.h>

extern migration_router_t* router_create(size_t max_endpoints);
extern void router_destroy(migration_router_t *router);

Test(router, basic_create_destroy) {
    migration_router_t *router = router_create(10);
    cr_assert_not_null(router);
    router_destroy(router);
}

Test(router, null_destroy) {
    router_destroy(NULL);
}
```

## Examples

### Example 1: Basic endpoint addition and routing

```
Input:
  router = router_create(5)
  router_add_endpoint(router, "/api/users", 0)
  router_route(router, "/api/users", &backend)

Output:
  router_create: Returns valid router pointer
  router_add_endpoint: Returns 0 (success)
  router_route: Returns 0, sets backend = 0

Explanation:
  Router created with capacity 5. Endpoint "/api/users" added on legacy backend (0).
  Routing query returns backend 0 since endpoint was registered on legacy system.
```

### Example 2: Migration workflow

```
Input:
  router = router_create(10)
  router_add_endpoint(router, "/api/products", 0)
  router_route(router, "/api/products", &backend1)
  router_migrate_endpoint(router, "/api/products")
  router_route(router, "/api/products", &backend2)

Output:
  router_create: Returns valid router pointer
  router_add_endpoint: Returns 0
  router_route (first call): Returns 0, sets backend1 = 0
  router_migrate_endpoint: Returns 0
  router_route (second call): Returns 0, sets backend2 = 1

Explanation:
  Endpoint starts on legacy backend (0). After migration, routing returns new backend (1).
  Migration changes the endpoint's backend assignment from 0 to 1.
```

### Example 3: Rollback scenario

```
Input:
  router = router_create(10)
  router_add_endpoint(router, "/api/orders", 0)
  router_migrate_endpoint(router, "/api/orders")
  router_rollback_endpoint(router, "/api/orders")
  router_route(router, "/api/orders", &backend)

Output:
  router_create: Returns valid router pointer
  router_add_endpoint: Returns 0
  router_migrate_endpoint: Returns 0
  router_rollback_endpoint: Returns 0
  router_route: Returns 0, sets backend = 0

Explanation:
  Endpoint migrated from legacy (0) to new (1), then rolled back to legacy (0).
  Final routing returns backend 0 after rollback.
```

### Example 4: Statistics tracking with multiple endpoints

```
Input:
  router = router_create(10)
  router_add_endpoint(router, "/api/users", 0)
  router_add_endpoint(router, "/api/products", 0)
  router_add_endpoint(router, "/api/orders", 1)
  router_get_stats(router, &legacy, &migrated)
  router_migrate_endpoint(router, "/api/users")
  router_get_stats(router, &legacy2, &migrated2)

Output:
  All add_endpoint calls: Return 0
  router_get_stats (first call): Returns 0, sets legacy = 2, migrated = 1
  router_migrate_endpoint: Returns 0
  router_get_stats (second call): Returns 0, sets legacy2 = 1, migrated2 = 2

Explanation:
  Initially 2 endpoints on legacy backend and 1 on new backend.
  After migrating one endpoint, counts change to 1 legacy and 2 migrated.
```

### Example 5: Error handling - invalid migration

```
Input:
  router = router_create(5)
  router_add_endpoint(router, "/api/auth", 1)
  result = router_migrate_endpoint(router, "/api/auth")

Output:
  router_create: Returns valid router pointer
  router_add_endpoint: Returns 0
  router_migrate_endpoint: Returns -1

Explanation:
  Endpoint registered on new backend (1). Migration only works for endpoints
  currently on legacy backend (0), so operation fails with -1.
```

### Example 6: Capacity limits

```
Input:
  router = router_create(2)
  router_add_endpoint(router, "/api/v1", 0)
  router_add_endpoint(router, "/api/v2", 0)
  result = router_add_endpoint(router, "/api/v3", 0)

Output:
  router_create: Returns valid router pointer
  First router_add_endpoint: Returns 0
  Second router_add_endpoint: Returns 0
  Third router_add_endpoint: Returns -1

Explanation:
  Router capacity is 2 endpoints. Third addition exceeds capacity and fails.
```

## Notes

- Endpoint strings must be copied internally; original strings may be freed by caller.
- String comparison is case-sensitive: "/API/users" and "/api/users" are different endpoints.
- Migration state transitions are strictly enforced: can only migrate from backend 0 to 1, and rollback from 1 to 0.
- Attempting to migrate an endpoint already on backend 1 returns error.
- Attempting to rollback an endpoint already on backend 0 returns error.
- Router does not validate endpoint format (e.g., whether it starts with "/"); any non-empty string is accepted.
- Statistics always reflect current state; counts should sum to total number of endpoints.
- Empty string "" is considered invalid for endpoint name.
- Maximum endpoint length is enforced to prevent excessive memory usage.

## Build Instructions

```bash
# Compile solution
gcc -Wall -Wextra -c solution.c -o solution.o

# Compile test
gcc -Wall -Wextra -c test_solution.c -o test.o

# Link with Criterion
gcc solution.o test.o -lcriterion -o test_runner

# Run tests
./test_runner
```

Or using the provided Makefile:

```bash
make test
```

To test the base stub implementation:

```bash
make test-base
```
