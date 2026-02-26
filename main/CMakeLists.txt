idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES board hub
    PRIV_REQUIRES driver
)