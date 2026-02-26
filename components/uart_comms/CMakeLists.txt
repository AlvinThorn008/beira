idf_component_register(SRCS "uart_comms.c" "packet.c"
                    PRIV_REQUIRES driver
                    REQUIRES board
                    INCLUDE_DIRS "include")
