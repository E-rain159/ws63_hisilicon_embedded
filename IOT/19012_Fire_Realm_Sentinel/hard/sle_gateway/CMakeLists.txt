#===============================================================================
# Copyright (C) 2024 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#===============================================================================
if(DEFINED CONFIG_SAMPLE_SUPPORT_SLE_GATEWAY_SERVER)
    set(SOURCES "${SOURCES}" "${CMAKE_CURRENT_SOURCE_DIR}/sle_server/src/SLE_Server_adv.c" "${CMAKE_CURRENT_SOURCE_DIR}/sle_server/src/SLE_Server.c" "${CMAKE_CURRENT_SOURCE_DIR}/sle_server/src/WiFi_STA.c" "${CMAKE_CURRENT_SOURCE_DIR}/sle_server/inc" PARENT_SCOPE)
elseif(DEFINED CONFIG_SAMPLE_SUPPORT_SLE_GATEWAY_CLIENT)
    set(SOURCES "${SOURCES}" "${CMAKE_CURRENT_SOURCE_DIR}/sle_client/src/aht20.c"   "${CMAKE_CURRENT_SOURCE_DIR}/sle_client/src/XGJP040.c""${CMAKE_CURRENT_SOURCE_DIR}/sle_client/src/aht20_test.c" "${CMAKE_CURRENT_SOURCE_DIR}/sle_client/src/ssd1306_fonts.c" "${CMAKE_CURRENT_SOURCE_DIR}/sle_client/src/ssd1306.c" "${CMAKE_CURRENT_SOURCE_DIR}/sle_client/src/SLE_Client.c" "${CMAKE_CURRENT_SOURCE_DIR}/sle_client/inc" PARENT_SCOPE)

endif()