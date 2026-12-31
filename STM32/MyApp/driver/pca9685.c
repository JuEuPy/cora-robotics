#include "pca9685.h"

#define PCA9685_TIMEOUT_MS 20U

#define PCA9685_MODE1       0x00U
#define PCA9685_MODE2       0x01U
#define PCA9685_LED0_ON_L   0x06U
#define PCA9685_EXTCLK      0x40U
#define PCA9685_OUTDRV      0x04U
#define PCA9685_INVRT       0x10U
#define PCA9685_OCH         0x08U
#define PCA9685_FULL_OFF    0x10U
#define PCA9685_CHANNEL_COUNT 16U
#define PCA9685_PRESCALE    0xFEU

#define PCA9685_SLEEP       0x10U
#define PCA9685_RESTART     0x80U
#define PCA9685_AI          0x20U

#define PCA9685_CLOCK_HZ    25000000U
#define PCA9685_PWM_COUNT   4096U

/* 초기화할 때 전달받아 보관할 통신 설정 */
static I2C_HandleTypeDef *pcaI2c = NULL;
static uint8_t pcaAddress = 0U;
static uint8_t pcaPrescale = 0U;
static bool isPcaReady = false;

/* PCA9685 내부 설정 공간에 1바이트 쓰기 */
static bool WritePca9685Register(
    uint8_t registerAddress,
    uint8_t value
)
{
    if (pcaI2c == NULL)
    {
        return false;
    }

    HAL_StatusTypeDef result = HAL_I2C_Mem_Write(
        pcaI2c,
        (uint16_t)(pcaAddress << 1U),
        registerAddress,
        I2C_MEMADD_SIZE_8BIT,
        &value,
        1U,
        PCA9685_TIMEOUT_MS
    );

    return result == HAL_OK;
}

static bool ReadPca9685Register(
    uint8_t registerAddress,
    uint8_t *value
)
{
    if (pcaI2c == NULL || value == NULL)
    {
        return false;
    }

    HAL_StatusTypeDef result = HAL_I2C_Mem_Read(
        pcaI2c,
        (uint16_t)(pcaAddress << 1U),
        registerAddress,
        I2C_MEMADD_SIZE_8BIT,
        value,
        1U,
        PCA9685_TIMEOUT_MS
    );

    return result == HAL_OK;
}

static bool CalculatePca9685Prescale(
    uint16_t frequencyHz,
    uint8_t *prescale
)
{
    if (frequencyHz == 0U || prescale == NULL)
    {
        return false;
    }

    uint32_t denominator = PCA9685_PWM_COUNT * frequencyHz;

    uint32_t divider =
        (PCA9685_CLOCK_HZ + denominator / 2U) / denominator;

    if (divider < 4U || divider > 256U)
    {
        return false;
    }

    *prescale = (uint8_t)(divider - 1U);

    return true;
}

/* 초기화는 전체 채널의 공통 주파수를 변경한다. ISR에서 호출하지 않는다.
 * NXP PCA9685: MODE1/2, PRE_SCALE 및 oscillator wake-up 절차 참조. */
bool InitPca9685(I2C_HandleTypeDef *i2cHandle, uint8_t address, uint16_t frequencyHz)
{
    uint8_t prescale = 0U;
    uint8_t oldMode = 0U;
    uint8_t outputMode = 0U;
    isPcaReady = false;

    if (i2cHandle == NULL || address < 0x08U || address > 0x77U ||
        !CalculatePca9685Prescale(frequencyHz, &prescale))
    {
        return false;
    }

    pcaI2c = i2cHandle;
    pcaAddress = address;
    if (!ReadPca9685Register(PCA9685_MODE1, &oldMode) ||
        !ReadPca9685Register(PCA9685_MODE2, &outputMode))
    {
        return false;
    }

    /* 이 드라이버는 내부 25 MHz 기준이다. 외부 클럭 모드는 임의 변경하지 않는다. */
    if ((oldMode & PCA9685_EXTCLK) != 0U)
    {
        return false;
    }

    uint8_t sleepMode = (uint8_t)((oldMode & (uint8_t)~PCA9685_RESTART) | PCA9685_SLEEP);
    if (!WritePca9685Register(PCA9685_MODE1, sleepMode) ||
        !WritePca9685Register(PCA9685_PRESCALE, prescale))
    {
        return false;
    }

    /* 비반전 출력, STOP 시 갱신, push-pull 출력. PWM 값 자체는 다른 채널에 쓰지 않는다. */
    outputMode = (uint8_t)((outputMode & (uint8_t)~(PCA9685_INVRT | PCA9685_OCH)) | PCA9685_OUTDRV);
    if (!WritePca9685Register(PCA9685_MODE2, outputMode))
    {
        return false;
    }

    uint8_t wakeMode = (uint8_t)((sleepMode & (uint8_t)~PCA9685_SLEEP) | PCA9685_AI);
    if (!WritePca9685Register(PCA9685_MODE1, wakeMode))
    {
        return false;
    }

    /* 데이터시트의 oscillator 시작 대기 최대 500 us보다 길게 대기. */
    HAL_Delay(1U);
    if (!WritePca9685Register(PCA9685_MODE1, (uint8_t)(wakeMode | PCA9685_RESTART)))
    {
        return false;
    }

    uint8_t actualPrescale = 0U;
    uint8_t actualMode = 0U;
    if (!ReadPca9685Register(PCA9685_PRESCALE, &actualPrescale) ||
        !ReadPca9685Register(PCA9685_MODE1, &actualMode) ||
        actualPrescale != prescale || (actualMode & PCA9685_SLEEP) != 0U ||
        (actualMode & PCA9685_AI) == 0U)
    {
        return false;
    }

    pcaPrescale = prescale;
    isPcaReady = true;
    return true;
}

/* pulseUs == 0: 해당 채널의 PWM 신호 중단. 모터 전원 차단/비상정지는 아니다.
 * 펄스 범위는 드라이버의 수치 범위만 검사한다. 관절 안전 범위는 상위 제어 책임이다. */
bool SetPca9685PulseUs(uint8_t channel, uint16_t pulseUs)
{
    if (!isPcaReady || pcaI2c == NULL || channel >= PCA9685_CHANNEL_COUNT)
    {
        return false;
    }

    uint8_t pwmBytes[4] = {0U, 0U, 0U, 0U};
    if (pulseUs == 0U)
    {
        pwmBytes[3] = PCA9685_FULL_OFF;
    }
    else
    {
        /* 실제 prescale 기준으로 변환한다. 내부 oscillator 오차는 별도 실측 필요. */
        uint64_t denominator = ((uint64_t)pcaPrescale + 1U) * 1000000U;
        uint64_t counts = ((uint64_t)pulseUs * PCA9685_CLOCK_HZ + denominator / 2U) / denominator;
        if (counts == 0U || counts >= PCA9685_PWM_COUNT)
        {
            return false;
        }
        pwmBytes[2] = (uint8_t)(counts & 0xFFU);
        pwmBytes[3] = (uint8_t)((counts >> 8U) & 0x0FU);
    }

    uint8_t registerAddress = (uint8_t)(PCA9685_LED0_ON_L + channel * 4U);
    HAL_StatusTypeDef result = HAL_I2C_Mem_Write(pcaI2c, (uint16_t)(pcaAddress << 1U),
        registerAddress, I2C_MEMADD_SIZE_8BIT, pwmBytes, sizeof(pwmBytes), PCA9685_TIMEOUT_MS);
    return result == HAL_OK;
}
