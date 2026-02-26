idf_component_register(SRCS "board.c" "system.c"
                    PRIV_REQUIRES driver
                    REQUIRES uart_comms hub
                    INCLUDE_DIRS "include")
