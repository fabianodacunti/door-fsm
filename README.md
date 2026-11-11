# door-fsm

> Código da série "Máquinas de Estados Finitos em Sistemas Embarcados", publicada no [Embarcados](https://embarcados.com.br/).

A C implementation of the state machine (FSM) of an automatic door, used as the running example of the series of articles above, written in Portuguese.

The repository contains two implementations of the **same model**, with the same public API (`door_fsm.h`) and the same platform operations (`door_platform.h`):

| File                   | Technique      | Article of the series |
| ---------------------- | -------------- | --------------------- |
| `src/door_fsm.c`       | `switch-case`  | Article 3 – *Da Teoria à Prática: Implementando FSMs em C* |
| `src/door_fsm_table.c` | table-driven   | Article 5 – *FSM Orientada a Tabelas: Implementando uma FSM Table-Driven em C* |

The same tests run against both implementations. If both pass, the behavior is the same: only the technique changes.

## The model

| State      | entry                                                   | exit                                                  |
| ---------- | ------------------------------------------------------- | ----------------------------------------------------- |
| `CLOSED`   | –                                                       | –                                                     |
| `OPENING`  | `platform_start_opening`, `platform_start_motion_timer` | `platform_stop_motor`, `platform_cancel_motion_timer` |
| `OPEN`     | –                                                       | –                                                     |
| `CLOSING`  | `platform_start_closing`, `platform_start_motion_timer` | `platform_stop_motor`, `platform_cancel_motion_timer` |
| `FAULT`    | `platform_disable_motor`, `platform_indicate_fault`     | –                                                     |

| Current state | Event [guard]                     | Transition action          | Next state |
| ------------- | --------------------------------- | -------------------------- | ---------- |
| `CLOSED`      | `OPEN_COMMAND`                    | –                          | `OPENING`  |
| `OPENING`     | `OPEN_LIMIT`                      | –                          | `OPEN`     |
| `OPENING`     | `MOTOR_FAULT` or `MOTION_TIMEOUT` | –                          | `FAULT`    |
| `OPEN`        | `CLOSE_COMMAND [passage_clear]`   | –                          | `CLOSING`  |
| `CLOSING`     | `CLOSED_LIMIT`                    | –                          | `CLOSED`   |
| `CLOSING`     | `OBSTACLE_DETECTED`               | `platform_signal_obstacle` | `OPENING`  |
| `CLOSING`     | `OPEN_COMMAND`                    | –                          | `OPENING`  |
| `CLOSING`     | `MOTOR_FAULT` or `MOTION_TIMEOUT` | –                          | `FAULT`    |
| `FAULT`       | `RESET [fault_cleared]`           | `platform_clear_fault`     | `OPENING`  |

On every transition, the order is: *exit* of the current state, transition action, state update and *entry* of the new state.

## Layout

```
door-fsm/
├── include/
│   ├── door_fsm.h            # states, events, door_init() and door_dispatch()
│   └── door_platform.h       # operations the machine asks from the hardware and the application
├── src/
│   ├── door_fsm.c            # switch-case implementation (article 3)
│   └── door_fsm_table.c      # table-driven implementation (article 5)
├── tests/
│   ├── fake_door_platform.c  # test version of door_platform.h (records the calls)
│   ├── fake_door_platform.h
│   └── test_door_fsm.c       # tests run on a PC, against both versions
├── .gitignore
├── CMakeLists.txt
├── LICENSE
└── README.md
```

The machine does not depend on a HAL, a microcontroller or an RTOS. Everything that touches the hardware goes through `door_platform.h`.

## Building and running the tests

With CMake:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Or directly with GCC (replace `door_fsm.c` with `door_fsm_table.c` to test the other version):

```sh
gcc -std=c11 -Wall -Wextra -Iinclude -Itests \
    src/door_fsm.c tests/fake_door_platform.c tests/test_door_fsm.c -o test_door_fsm
./test_door_fsm
```

## Porting to a microcontroller

1. Implement the functions of `door_platform.h` with the motor driver, a timer and the fault indication of your hardware.
2. When the motion timer expires, send `door_event_motion_timeout` to the machine.
3. Keep `passage_clear` and `fault_cleared` up to date from the sensors and the diagnostics.
4. Call `door_init()` only after confirming that the door is closed.
5. Always call `door_dispatch()` from a single context (superloop or task). Interrupts should only queue events.

## Disclaimer

This is a teaching example of the structure of a state machine, not a safety controller. A real product needs fault supervision in every relevant state, interlocks and the safety mechanisms required by the standards that apply to the equipment.

## License

MIT. See [LICENSE](LICENSE).
