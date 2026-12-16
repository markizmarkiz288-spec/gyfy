#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <random>
#include <vector>

using namespace geode::prelude;

static std::vector<int> parseIds(std::string const& s) {
    std::vector<int> out;
    for (auto const& part : utils::string::split(s, ",")) {
        auto n = numFromString<int>(utils::string::trim(part));
        if (n.isOk()) out.push_back(n.unwrap());
    }
    return out;
}

class $modify(AutoDecorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto winSize = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setID("auto-decor-menu"_spr);
        menu->setPosition({winSize.width - 45.f, winSize.height - 110.f});

        auto spr = ButtonSprite::create("Decor");
        spr->setScale(0.6f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(AutoDecorUI::onAutoDecor)
        );
        menu->addChild(btn);
        this->addChild(menu, 100);

        return true;
    }

    void onAutoDecor(CCObject*) {
        auto selectedArr = this->getSelectedObjects();
        if (!selectedArr || selectedArr->count() == 0) {
            FLAlertLayer::create("Auto Decor", "Сначала выдели объекты!", "OK")->show();
            return;
        }

        auto pool = parseIds(Mod::get()->getSettingValue<std::string>("decor-ids"));
        if (pool.empty()) {
            FLAlertLayer::create(
                "Auto Decor",
                "Укажи ID декор-объектов в настройках мода (через запятую).",
                "OK"
            )->show();
            return;
        }

        int density = static_cast<int>(Mod::get()->getSettingValue<int64_t>("density"));
        float minS = static_cast<float>(Mod::get()->getSettingValue<double>("min-scale"));
        float maxS = static_cast<float>(Mod::get()->getSettingValue<double>("max-scale"));
        if (maxS < minS) std::swap(minS, maxS);
        bool rotate = Mod::get()->getSettingValue<bool>("random-rotation");

        // копируем список, чтобы не итерироваться по массиву выделения во время создания объектов
        std::vector<GameObject*> targets;
        for (auto obj : CCArrayExt<GameObject*>(selectedArr)) targets.push_back(obj);

        std::mt19937 rng{std::random_device{}()};
        auto rnd = [&](float a, float b) {
            return std::uniform_real_distribution<float>(a, b)(rng);
        };

        int created = 0;
        for (auto obj : targets) {
            auto rect = obj->getObjectRect();
            for (int i = 0; i < density; i++) {
                bool top = rnd(0.f, 1.f) > 0.5f;
                float x = rnd(rect.getMinX(), rect.getMaxX());
                float y = top
                    ? rect.getMaxY() + rnd(0.f, 15.f)
                    : rect.getMinY() - rnd(0.f, 15.f);

                int id = pool[std::uniform_int_distribution<size_t>(0, pool.size() - 1)(rng)];
                auto d = m_editorLayer->createObject(id, ccp(x, y), false);
                if (!d) continue;

                float s = rnd(minS, maxS);
                d->updateCustomScaleX(s);
                d->updateCustomScaleY(s);
                if (rotate) d->setRotation(rnd(0.f, 360.f));
                created++;
            }
        }

        Notification::create(
            fmt::format("Auto Decor: добавлено {} объектов", created),
            NotificationIcon::Success
        )->show();
    }
};
