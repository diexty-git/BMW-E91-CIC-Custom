# N47 native renderer launch contract

The current runtime implementation in src/runtime/log.c calls QNX spawn(path, 3, fd_map, NULL, argv, NULL). stdin is SPAWN_FDCLOSED; stdout and stderr map to the plugin log. The public spawn_logged contract does not promise inheritance of arbitrary IPC descriptors.

Do not register or launch the experimental renderer through spawn_logged until descriptor inheritance is explicitly established. Linux fork tests do not establish QNX spawn behavior.

Proposed additive API: a worker-only spawn callback with one explicitly mapped IPC descriptor, fixed child descriptor 3, stdout/stderr logging preserved, stdin closed. Validate host struct_size and callback before use. Do not change the existing spawn_logged contract or use a global descriptor remapping in HmiMain. Verify QNX SDK spawn semantics and close-on-exec behavior before implementing the target adapter.

Acceptance: child receives only intended IPC endpoint; parent closes child endpoint; unrelated descriptors do not leak; failure closes resources; STOP and visibility loss terminate renderer; recovery runs separately after reaping. Test on host and target separately. No installation or ECU access authorized by these tests.
