option(KV_SANITIZE_ADDRESS "Enable AddressSanitizer and UBSan" OFF)
option(KV_SANITIZE_THREAD "Enable ThreadSanitizer" OFF)

if(KV_SANITIZE_ADDRESS AND KV_SANITIZE_THREAD)
  message(FATAL_ERROR "ASan and TSan cannot be enabled together")
endif()

if(KV_SANITIZE_ADDRESS)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
elseif(KV_SANITIZE_THREAD)
  add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
  add_link_options(-fsanitize=thread)
endif()
