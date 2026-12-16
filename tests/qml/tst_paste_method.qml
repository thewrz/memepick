import QtQuick
import QtTest
import "../../src"

TestCase {
    id: testCase

    name: "PasteMethodSetting"
    when: windowShown
    visible: true
    width: 500
    height: 400

    Component {
        id: settingComponent

        PasteMethodSetting {
            id: setting

            width: 400
            method: "kwin"
            kwinAvailable: true
            onChosen: method => setting.method = method
        }
    }

    function checkedMethods(setting) {
        return ["kwin", "portal", "manual"].filter(name => findChild(setting, name).checked);
    }

    function test_clickingChoosesExactlyOneMethod() {
        const setting = createTemporaryObject(settingComponent, testCase);
        compare(checkedMethods(setting), ["kwin"]);
        for (const name of ["manual", "portal", "kwin"]) {
            mouseClick(findChild(setting, name));
            compare(setting.method, name);
            compare(checkedMethods(setting), [name]);
        }
    }

    function test_theKWinHintSaysWhenThePortalStandsIn() {
        const setting = createTemporaryObject(settingComponent, testCase);
        const available = setting.choices[0].hint;
        setting.kwinAvailable = false;
        verify(setting.choices[0].hint !== available);
        verify(setting.choices[0].hint.includes("portal"));
    }
}
