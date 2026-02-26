idf_component_register(SRCS "hub.c" "packet.c"
                    PRIV_REQUIRES driver
                    REQUIRES board
                    INCLUDE_DIRS "include")
