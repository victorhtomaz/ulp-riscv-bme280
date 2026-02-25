idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES ulp)

set(ulp_app_name "read_bme280")
set(ulp_sources "ulp/read_bme280.c" "ulp/bme280_comp.c")

ulp_embed_binary(${ulp_app_name} "${ulp_sources}" "${ulp_exp_dep_srcs}")