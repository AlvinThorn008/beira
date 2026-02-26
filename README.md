# _Beira Rio_


This project provides the framework for the seat node component of the SAFEGOALS system. It handles messages from the hub and aggregrates sensor data for multi-seat metrics.


## How to use example
We encourage the users to use the example as a template for the new projects.
A recommended way is to follow the instructions on a [docs page](https://docs.espressif.com/projects/esp-idf/en/latest/api-guides/build-system.html#start-a-new-project).

## Project structure
The project is organized as a set of components that can be easily referenced one another. 

Below is an short explanation of the file tree:

```
├── components
│   ├── board            # Board initialization, selection, GPIO assignments and useful constants. The main controller also exists here.
│   ├── peripheral       # Sensor functionality
│   ├── hub              # Hub message parsing and response
│   └── uart_comms       # Local UART message parsing and response
├── main                 # Calls board code
│   ├── CMakeLists.txt
│   └── main.c
└── README.md                  This is the file you are currently reading
```

## Shared code
A large portion of the code is shared between the primary and secondary ESPs so in order avoid duplication, this single codebase can be compiled for both ESPs by setting appropriate macros:

- `#define CONFIG_BOARD_TYPE_MASTER` - To compile as the primary ESP
- `#define CONFIG_BOARD_TYPE_SLAVE` - To compile as the secondary ESP

See [board.h](components/board/include/board.h) for details.