#include <cjson/cJSON.h>
#include <stdbool.h>
#include <stddef.h>

int main(void)
{
    cJSON *sample = cJSON_Parse("{\"vehicleId\":1}");
    if (sample == NULL)
    {
        return 1;
    }

    const cJSON *vehicleId = cJSON_GetObjectItemCaseSensitive(sample, "vehicleId");
    bool isValid = cJSON_IsNumber(vehicleId) && vehicleId->valuedouble == 1.0;
    cJSON_Delete(sample);
    return isValid ? 0 : 1;
}
