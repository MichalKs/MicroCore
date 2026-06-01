template<typename TGpioPin>
class Led
{
public:

    explicit Led(TGpioPin& gpio, bool activeHigh = true) :
        _gpio(gpio),
        _activeHigh(activeHigh)
    {
    }

    void on()
    {
        _gpio.set(_activeHigh);
    }

    void off()
    {
        _gpio.set(!_activeHigh);
    }

    bool isOn() const
    {
        return _gpio.get() == _activeHigh;
    }

    void toggle()
    {
        if(isOn())
        {
            off();
        }
        else
        {
            on();
        }
    }

private:

    TGpioPin& _gpio;
    bool _activeHigh;
};